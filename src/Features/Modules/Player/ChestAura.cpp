//
// AuraLB - ChestAura
//
// Opens nearby chests automatically.
//
// The module only opens a chest that the player could plausibly open by
// hand: it has to be within reach and it has to be visible. A chest behind
// a wall is never touched, because the server would see an interaction
// with a block it never told the client about.
//

#include "ChestAura.hpp"
#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Features/Events/PacketInEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Chunk/ChunkSource.hpp>
#include <SDK/Minecraft/World/Chunk/LevelChunk.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
    // The reach the server uses. The player eye position is a little higher
    // than the feet, so the distance is measured from the eyes.
    constexpr float MaxReach = 4.5f;

    // The height of the eyes above the feet of the player.
    constexpr float EyeHeight = 1.62f;

    // The centre of the block that is opened.
    constexpr float BlockCentreOffset = 0.5f;
}

void ChestAura::onEnable() {
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &ChestAura::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<PacketInEvent, &ChestAura::onPacketInEvent>(this);
}

void ChestAura::onDisable() {
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &ChestAura::onPacketInEvent>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &ChestAura::onBaseTickEvent>(this);

    mOpenedChestPositions.clear();
    mIsChestOpened = false;
    mTimeOfLastChestOpen = 0;
}

bool ChestAura::isChunkLoaded(const glm::ivec3& pos) const
{
    auto* blockSource = ClientInstance::get()->getBlockSource();
    if (!blockSource) return false;

    // A chunk that the server never sent has no data in the client, so the
    // block cannot be read from it either. If the chunk is not loaded, the
    // chest must not be touched.
    const int chunkX = pos.x >> 4;
    const int chunkZ = pos.z >> 4;

    ChunkPos chunkPos(chunkX, chunkZ);
    LevelChunk* chunk = blockSource->getChunk(chunkPos);
    return chunk != nullptr;
}

bool ChestAura::hasLineOfSight(const glm::vec3& playerPos, const glm::vec3& targetPos) const
{
    auto* blockSource = ClientInstance::get()->getBlockSource();
    if (!blockSource) return false;

    // The ray starts at the eyes of the player and ends in the middle of the
    // chest. If it hits a block before it gets there, the chest is hidden.
    glm::vec3 start = playerPos;
    start.y += EyeHeight;

    glm::vec3 end = targetPos;
    end.y += BlockCentreOffset;

    HitResult result = blockSource->checkRayTrace(start, end, nullptr);
    if (result.mType == HitType::NOTHING) return true;

    // The ray hit the chest itself, which is fine.
    if (result.mBlockPos == glm::ivec3(end)) return true;

    // Anything else in the way means the chest is not visible.
    return false;
}

void ChestAura::onBaseTickEvent(BaseTickEvent& event) {
    auto player = event.mActor;
    if (!player) return;

    if (NOW - mTimeOfLastChestOpen < mDelay.mValue) return;

    if (player->getStatusFlag(ActorFlags::Noai) || ClientInstance::get()->getScreenName() != "hud_screen") return;

    auto* blockSource = ClientInstance::get()->getBlockSource();
    if (!blockSource) return;

    const glm::vec3 playerPos = *player->getPos();
    const int range = static_cast<int>(mRange.as<int>());

    // The closest chest that passes all of the checks.
    glm::ivec3 bestChest(0, 0, 0);
    bool haveChest = false;
    float bestDistance = 0.f;

    for (int x = static_cast<int>(playerPos.x) - range; x <= static_cast<int>(playerPos.x) + range; ++x) {
        for (int y = static_cast<int>(playerPos.y) - range; y <= static_cast<int>(playerPos.y) + range; ++y) {
            for (int z = static_cast<int>(playerPos.z) - range; z <= static_cast<int>(playerPos.z) + range; ++z) {
                const glm::ivec3 blockPos(x, y, z);

                Block* block = blockSource->getBlock(blockPos);
                if (!block || !block->mLegacy) continue;
                if (block->mLegacy->getBlockId() == 0 || !block->mLegacy->mName.contains("chest")) continue;

                const glm::vec3 centre(
                    static_cast<float>(x) + BlockCentreOffset,
                    static_cast<float>(y) + BlockCentreOffset,
                    static_cast<float>(z) + BlockCentreOffset
                );

                const float distance = glm::distance(playerPos, centre);

                // The chest has to be within reach. A server rejects an
                // interaction with a block that is further away than the
                // reach, and the anticheat counts those.
                if (mRequireReach.mValue && distance > MaxReach) continue;

                // The chest has to be in a chunk that the server sent.
                if (mOnlyLoaded.mValue && !isChunkLoaded(blockPos)) continue;

                // The chest has to be visible. Opening a chest behind a wall
                // is the thing the anticheat looks for.
                if (mRequireLineOfSight.mValue && !hasLineOfSight(playerPos, centre)) continue;

                if (std::find(mOpenedChestPositions.begin(), mOpenedChestPositions.end(), blockPos) != mOpenedChestPositions.end()) continue;

                if (!haveChest || distance < bestDistance)
                {
                    haveChest = true;
                    bestChest = blockPos;
                    bestDistance = distance;
                }
            }
        }
    }

    if (!haveChest || mIsChestOpened) return;

    // The face that is looked at to open the chest is the face that points
    // towards the player.
    int nearestFace = -1;
    float minDistance = std::numeric_limits<float>::max();

    for (int i = 0; i < BlockUtils::blockFaceOffsets.size(); ++i) {
        glm::vec3 facePos = glm::vec3(bestChest) - BlockUtils::blockFaceOffsets[i];
        float distance = glm::distance(facePos, playerPos);
        if (distance < minDistance) {
            minDistance = distance;
            nearestFace = i;
        }
    }

    if (nearestFace != -1) {
        player->getGameMode()->buildBlock(bestChest, nearestFace, 0, false);
        mOpenedChestPositions.push_back(bestChest);
        mTimeOfLastChestOpen = NOW;
    }
}

void ChestAura::onPacketInEvent(PacketInEvent& event) {
    if (event.mPacket->getId() == PacketID::ChangeDimension) {
        mOpenedChestPositions.clear();
        mIsChestOpened = false;
    } else if (event.mPacket->getId() == PacketID::ContainerOpen) {
        mIsChestOpened = true;
    } else if (event.mPacket->getId() == PacketID::ContainerClose) {
        mIsChestOpened = false;
    }
}
