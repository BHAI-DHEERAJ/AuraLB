//
// AuraLB - rtp command
//

#include "RtpCommand.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include <Features/FeatureManager.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/LoopbackPacketSender.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>
#include <SDK/Minecraft/Actor/ActorType.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Chunk/ChunkSource.hpp>
#include <SDK/Minecraft/World/Chunk/LevelChunk.hpp>
#include <SDK/Minecraft/World/Chunk/SubChunk.hpp>
#include <SDK/Minecraft/World/Chunk/SubChunkBlockStorage.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

#include "spdlog/spdlog.h"

namespace
{
    // How many storage / machine blocks a chunk needs before it is considered
    // a base. Four chests is the classic "someone lives here" signal.
    constexpr int MinStorageBlocks = 4;

    // The hard cap of blocks that are counted in a single chunk. Without it a
    // chunk that is entirely made of chests would dominate the score.
    constexpr int MaxCountedBlocks = 40;

    // The block names that count as storage or as an item machine. This is the
    // same set that the StorageDetector module highlights.
    //
    // NOTE: "enchanting_table" is the enchanting table, "e_table" is what
    // players call it.
    const char* const StorageBlocks[] = {
        // Storage
        "chest", "trapped_chest", "ender_chest", "barrel", "shulker_box",
        "bookshelf", "hopper", "dropper", "dispenser", "furnace",
        "blast_furnace", "smoker", "brewing_stand", "crafter", "jukebox",
        "lectern", "decorated_pot", "campfire", "beehive", "bee_nest",
        "chest_with_horse", "hopper_with_horse",
        // Enchanting table (players call it "e table")
        "enchanting_table",
        // Item machines
        "anvil", "piston", "sticky_piston", "observer", "dropper",
        // Redstone
        "redstone_torch", "redstone_wire", "redstone_block", "repeater",
        "comparator", "lever", "target", "note_block",
        // Spawners
        "mob_spawner", "spawner",
    };

    // The spawner block, counted separately because a spawner on its own is a
    // much stronger signal than a chest.
    const char* const SpawnerBlocks[] = {
        "mob_spawner", "spawner",
    };

    std::string toLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    bool nameInList(const std::string& name, const char* const* list, size_t count)
    {
        for (size_t i = 0; i < count; i++)
        {
            if (name == list[i]) return true;
        }
        return false;
    }

    bool isStorageBlock(const std::string& name)
    {
        return nameInList(name, StorageBlocks, sizeof(StorageBlocks) / sizeof(StorageBlocks[0]));
    }

    bool isSpawnerBlock(const std::string& name)
    {
        return nameInList(name, SpawnerBlocks, sizeof(SpawnerBlocks) / sizeof(SpawnerBlocks[0]));
    }

    // A disconnect packet with no reason.    // The Bedrock "Disconnect" packet (0x05).
    //
    // The wire layout is:
    //   reason                : varint  (DisconnectFailReason)
    //   hideDisconnectionScreen: bool
    //   message               : string  (only written when the screen is shown)
    //   filteredMessage       : string
    //
    // It has to live outside of the function, a local class is not allowed
    // to have static data members.
    class DisconnectPacket : public Packet
    {
    public:
        static const PacketID ID = PacketID::Disconnect;

        // 0 is "unknown", the server only uses this for telemetry.
        int32_t mReason = 0;
        // When this is false the server sends its own message and the two
        // strings below are not written to the wire at all.
        bool mHideDisconnectionScreen = false;
        std::string mMessage;
        std::string mFilteredMessage;

        PacketID getId() override { return PacketID::Disconnect; }
    };
}

void RtpCommand::execute(const std::vector<std::string>& args)
{
    // .rtp                    -> the dimension the player is in
    // .rtp end                -> the end
    // .rtp nether             -> the nether
    // .rtp end nether         -> both, in any order
    //
    // Every dimension token is parsed independently, so "/rtp end nether" and
    // "/rtp nether end" behave exactly the same way.
    bool wantsOverworld = false;
    bool wantsNether = false;
    bool wantsEnd = false;

    for (size_t i = 1; i < args.size(); i++)
    {
        Dimension dimension = Dimension::Overworld;
        if (!parseDimension(args[i], dimension))
        {
            ChatUtils::displayClientMessage("§cUnknown dimension: §6" + args[i] + "§c.");
            ChatUtils::displayClientMessage("§7Use §6.rtp§7, §6.rtp end§7, §6.rtp nether§7 or §6.rtp end nether§7.");
            return;
        }

        switch (dimension)
        {
        case Dimension::Nether: wantsNether = true; break;
        case Dimension::TheEnd: wantsEnd = true; break;
        case Dimension::Overworld:
        default: wantsOverworld = true; break;
        }
    }

    // A player can only ever be inside one dimension, so when several
    // dimensions are requested the one the player is currently in wins.
    // When no dimension was named at all, the current dimension is searched.
    const CurrentDimension current = detectDimensionSafe();
    const Dimension target = resolveDimension(current, wantsOverworld, wantsNether, wantsEnd);

    if (target == Dimension::Overworld && current == CurrentDimension::Overworld)
    {
        searchAndTeleport(Dimension::Overworld);
        return;
    }
    if (target == Dimension::Nether && current == CurrentDimension::Nether)
    {
        searchAndTeleport(Dimension::Nether);
        return;
    }
    if (target == Dimension::TheEnd && current == CurrentDimension::TheEnd)
    {
        searchAndTeleport(Dimension::TheEnd);
        return;
    }

    // The player asked for a dimension they are not in.
    ChatUtils::displayClientMessage("§cYou are in the §6" + std::string(currentDimensionName(current)) +
                                   "§c, not in the §6" + dimensionName(target) + "§c.");
    ChatUtils::displayClientMessage("§7Only the chunks of the dimension you are in can be searched.");
}

const char* RtpCommand::dimensionName(Dimension dimension)
{
    switch (dimension)
    {
    case Dimension::Nether: return "nether";
    case Dimension::TheEnd: return "end";
    case Dimension::Overworld:
    default: return "overworld";
    }
}

const char* RtpCommand::currentDimensionName(CurrentDimension dimension)
{
    switch (dimension)
    {
    case CurrentDimension::Overworld: return "overworld";
    case CurrentDimension::Nether: return "nether";
    case CurrentDimension::TheEnd: return "end";
    case CurrentDimension::Unknown:
    default: return "unknown";
    }
}

RtpCommand::CurrentDimension RtpCommand::detectDimensionSafe()
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return CurrentDimension::Unknown;

    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return CurrentDimension::Unknown;

    // The world height is the only reliable way to tell the dimensions apart
    // with the APIs that are available here: the overworld is 320 tall, the
    // nether is 128 and the end is 256.
    const int height = blockSource->getBuildHeight();
    const int depth = blockSource->getBuildDepth();

    // The total height of the world.
    const int total = height - depth;

    if (total >= 300) return CurrentDimension::Overworld;
    if (total <= 160) return CurrentDimension::Nether;
    return CurrentDimension::TheEnd;
}

RtpCommand::Dimension RtpCommand::pickTargetDimension(CurrentDimension current, bool wantsOverworld, bool wantsNether,
                                                        bool wantsEnd)
{
    // The dimension the player is in always wins, because that is the only
    // dimension the client has chunks for.
    if (current == CurrentDimension::Overworld && wantsOverworld) return Dimension::Overworld;
    if (current == CurrentDimension::Nether && wantsNether) return Dimension::Nether;
    if (current == CurrentDimension::TheEnd && wantsEnd) return Dimension::TheEnd;

    // The player asked for dimensions they are not in. Report the first
    // requested one so the message names the dimension that was asked for.
    if (wantsNether) return Dimension::Nether;
    if (wantsEnd) return Dimension::TheEnd;
    if (wantsOverworld) return Dimension::Overworld;

    return Dimension::Overworld;
}

// Works out which dimension should be searched.
//
// "requested" holds the dimensions that were named on the command line. When
// nothing was named the current dimension is searched, because that is the
// only one the client has chunks for.
RtpCommand::Dimension RtpCommand::resolveDimension(CurrentDimension current, bool wantsOverworld, bool wantsNether,
                                                     bool wantsEnd)
{
    // Nothing was asked for, so search where the player is standing.
    if (!wantsOverworld && !wantsNether && !wantsEnd)
    {
        switch (current)
        {
        case CurrentDimension::Nether: return Dimension::Nether;
        case CurrentDimension::TheEnd: return Dimension::TheEnd;
        case CurrentDimension::Overworld:
        case CurrentDimension::Unknown:
        default: return Dimension::Overworld;
        }
    }

    return pickTargetDimension(current, wantsOverworld, wantsNether, wantsEnd);
}

bool RtpCommand::parseDimension(const std::string& arg, Dimension& out)
{
    const std::string lower = toLower(arg);

    if (lower == "end" || lower == "the_end" || lower == "theend")
    {
        out = Dimension::TheEnd;
        return true;
    }
    if (lower == "nether" || lower == "the_nether" || lower == "thenether")
    {
        out = Dimension::Nether;
        return true;
    }
    if (lower == "overworld" || lower == "normal" || lower == "world")
    {
        out = Dimension::Overworld;
        return true;
    }
    return false;
}

void RtpCommand::searchAndTeleport(Dimension dimension)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;

    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource)
    {
        ChatUtils::displayClientMessage("§cThe world is not loaded yet.");
        return;
    }

    Actor* player = ci->getLocalPlayer();
    if (!player)
    {
        ChatUtils::displayClientMessage("§cYou are not in a world.");
        return;
    }

    ChunkSource* chunkSource = blockSource->mChunkSource;
    if (!chunkSource)
    {
        ChatUtils::displayClientMessage("§cThe chunk source is not available.");
        return;
    }

    // The client only has the data of the chunks that are loaded. Those are
    // the only chunks that can be searched.
    //
    // NOTE: chunkStorage is the raw member of ChunkSource. The virtual
    // getStorage() accessor is declared but never defined in the SDK, so it
    // cannot be called.
    const auto& storage = chunkSource->chunkStorage;
    if (storage.empty())
    {
        ChatUtils::displayClientMessage("§cNo chunks are loaded, wait for the world to load.");
        return;
    }

    // The client can only look at the chunks of the dimension it is in, so
    // asking for a different dimension than the current one cannot work.
    const CurrentDimension current = detectDimensionSafe();
    const bool wantsCurrent = (dimension == Dimension::Overworld && current == CurrentDimension::Overworld) ||
                               (dimension == Dimension::Nether && current == CurrentDimension::Nether) ||
                               (dimension == Dimension::TheEnd && current == CurrentDimension::TheEnd);

    if (!wantsCurrent)
    {
        ChatUtils::displayClientMessage("§cYou are in the §6" + std::string(currentDimensionName(current)) + "§c, not in the §6" +
                                       dimensionName(dimension) + "§c.");
        ChatUtils::displayClientMessage("§7Only the chunks of the dimension you are in can be searched.");
        return;
    }

    ChatUtils::displayClientMessage("§7Searching §6" + std::to_string(storage.size()) + "§7 loaded chunks for a base...");

    const glm::vec3 playerPos = *player->getPos();
    const int playerChunkX = static_cast<int>(std::floor(playerPos.x)) >> 4;
    const int playerChunkZ = static_cast<int>(std::floor(playerPos.z)) >> 4;

    struct Candidate
    {
        int chunkX = 0;
        int chunkZ = 0;
        int storageBlocks = 0;
        int spawners = 0;
        int score = 0;
        float distance = 0.f;
        glm::ivec3 blockPos = glm::ivec3(0, 0, 0);
        std::string blockName;
    };

    std::vector<Candidate> candidates;

    for (const auto& [chunkPos, weakChunk] : storage)
    {
        // The map only holds a weak reference, and a chunk can be unloaded
        // while the command runs, so the chunk is fetched again through the
        // block source.
        LevelChunk* chunk = blockSource->getChunk(chunkPos);
        if (!chunk) continue;

        // The key of the storage map is the chunk position.
        const int chunkX = chunkPos.x;
        const int chunkZ = chunkPos.y;

        Candidate candidate;
        candidate.chunkX = chunkX;
        candidate.chunkZ = chunkZ;

        const auto& subChunks = chunk->getSubChunks();
        for (const auto& subChunk : subChunks)
        {
            SubChunkBlockStorage* blockStorage = subChunk.mBlocksReadPtr[0];
            if (!blockStorage) continue;

            const int subY = subChunk.mAbsoluteIndex * 16;

            for (uint16_t x = 0; x < 16; x++)
            {
                for (uint16_t z = 0; z < 16; z++)
                {
                    for (uint16_t y = 0; y < 16; y++)
                    {
                        const uint16_t elementId = (x * 0x10 + z) * 0x10 + (y & 0xf);
                        const Block* block = blockStorage->getElement(elementId);
                        if (!block || !block->mLegacy) continue;
                        if (block->mLegacy->getBlockId() == 0) continue;

                        const std::string name = toLower(block->mLegacy->mName);
                        if (name.empty()) continue;

                        if (isSpawnerBlock(name))
                        {
                            candidate.spawners++;
                            if (candidate.blockName.empty())
                            {
                                candidate.blockPos = glm::ivec3(chunkX * 16 + x, subY + y, chunkZ * 16 + z);
                                candidate.blockName = name;
                            }
                            continue;
                        }

                        if (!isStorageBlock(name)) continue;

                        if (candidate.storageBlocks < MaxCountedBlocks) candidate.storageBlocks++;
                        if (candidate.blockName.empty())
                        {
                            candidate.blockPos = glm::ivec3(chunkX * 16 + x, subY + y, chunkZ * 16 + z);
                            candidate.blockName = name;
                        }
                    }
                }
            }
        }

        // The score combines the amount of storage with the spawners, which
        // are a much stronger signal on their own.
        candidate.score = candidate.storageBlocks + candidate.spawners * 6;

        // A chunk needs at least four storage blocks, or a spawner, to be
        // considered a base.
        if (candidate.storageBlocks < MinStorageBlocks && candidate.spawners == 0) continue;

        const float dx = static_cast<float>(chunkX - playerChunkX) * 16.f;
        const float dz = static_cast<float>(chunkZ - playerChunkZ) * 16.f;
        candidate.distance = std::sqrt(dx * dx + dz * dz);

        candidates.push_back(std::move(candidate));
    }

    if (candidates.empty())
    {
        ChatUtils::displayClientMessage("§cNo base was found in the loaded chunks.");
        ChatUtils::displayClientMessage("§7Only the chunks near you are loaded, so a base further away cannot be found.");
        return;
    }

    // Pick the best candidate: the highest score wins, but a candidate that
    // is very far away is worth less than a slightly weaker one nearby.
    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        // Do not weigh the distance too heavily, otherwise the search always
        // ends up in the next chunk.
        const float aValue = static_cast<float>(a.score) - a.distance / 128.f;
        const float bValue = static_cast<float>(b.score) - b.distance / 128.f;
        if (aValue != bValue) return aValue > bValue;
        return a.distance < b.distance;
    });

    const Candidate& best = candidates.front();

    // Build the report.
    std::string details = std::to_string(best.storageBlocks) + " storage block(s)";
    if (best.spawners > 0) details += ", " + std::to_string(best.spawners) + " spawner(s)";

    ChatUtils::displayClientMessage("§aFound a base: §6" + details + "§a.");
    ChatUtils::displayClientMessage("§7Chunk §6" + std::to_string(best.chunkX) + ", " + std::to_string(best.chunkZ) +
                                   "§7, §6" + std::to_string(static_cast<int>(best.distance)) + "m§7 away.");

    // Teleport next to the detected block.
    glm::vec3 target(static_cast<float>(best.blockPos.x) + 0.5f,
                     static_cast<float>(best.blockPos.y) + 1.0f,
                     static_cast<float>(best.blockPos.z) + 0.5f);

    // Do not teleport inside a solid block - step up until the spot is free.
    for (int i = 0; i < 3; i++)
    {
        const Block* blockAt = blockSource->getBlock(glm::ivec3(
            static_cast<int>(std::floor(target.x)),
            static_cast<int>(std::floor(target.y)),
            static_cast<int>(std::floor(target.z))));
        if (!blockAt || !blockAt->mLegacy || blockAt->mLegacy->getBlockId() == 0) break;
        target.y += 1.f;
    }

    // Move the player with a teleport packet. Unlike a local position
    // change this is acknowledged by the server, so the player really ends
    // up at the base instead of being pulled back.
    auto movePacket = MinecraftPackets::createPacket<MovePlayerPacket>();
    movePacket->mPos = target;
    movePacket->mPlayerID = player->getRuntimeID();
    movePacket->mResetPosition = PositionMode::Teleport;
    movePacket->mOnGround = true;
    movePacket->mRidingID = -1;
    movePacket->mCause = TeleportationCause::Command;
    movePacket->mSourceEntityType = ActorType::Player;
    movePacket->mTick = 0;

    if (LoopbackPacketSender* sender = ci->getPacketSender())
    {
        sender->sendToServer(movePacket.get());
    }
    // Also move the local position so the client does not fight the
    // server for a frame.
    player->setPosition(target);

    ChatUtils::displayClientMessage("§aTeleported to §6" +
                                   std::to_string(static_cast<int>(target.x)) + ", " +
                                   std::to_string(static_cast<int>(target.y)) + ", " +
                                   std::to_string(static_cast<int>(target.z)) + "§a.");

    // The instant kick option sends a disconnect packet right after the
    // teleport, which is what people usually want when they are raiding and
    // do not want to be traced back.
    kickPlayer();
}

void RtpCommand::kickPlayer()
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;

    LoopbackPacketSender* sender = ci->getPacketSender();
    if (!sender) return;

    auto packet = std::make_shared<DisconnectPacket>();
    sender->send(packet.get());
}

std::vector<std::string> RtpCommand::getAliases() const
{
    return { "rtp", "findbase", "base" };
}

std::string RtpCommand::getDescription() const
{
    return "Finds a base in the loaded chunks and teleports to it";
}

std::string RtpCommand::getUsage() const
{
    return "Usage: .rtp [end] [nether]";
}
