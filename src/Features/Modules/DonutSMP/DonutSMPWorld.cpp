//
// AuraLB - DonutSMP shared world scanning
//

#include "DonutSMPWorld.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>

#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>

namespace
{
    std::string donutWorldToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    bool donutWorldNameIs(const std::string& name, const char* target)
    {
        return name == target;
    }

    bool donutWorldNameStartsWith(const std::string& name, const char* prefix)
    {
        const size_t len = std::strlen(prefix);
        if (name.size() < len) return false;
        return name.compare(0, len, prefix) == 0;
    }
}

DonutSMP::StorageKind DonutSMP::classifyStorage(const std::string& name)
{
    if (donutWorldNameIs(name, "trapped_chest")) return StorageKind::TrappedChest;
    if (donutWorldNameIs(name, "ender_chest")) return StorageKind::EnderChest;
    if (donutWorldNameIs(name, "chest")) return StorageKind::Chest;
    if (donutWorldNameIs(name, "barrel")) return StorageKind::Barrel;
    if (donutWorldNameStartsWith(name, "shulker_box")) return StorageKind::ShulkerBox;
    if (donutWorldNameIs(name, "bookshelf")) return StorageKind::Bookshelf;
    if (donutWorldNameIs(name, "hopper")) return StorageKind::Hopper;
    if (donutWorldNameIs(name, "dropper")) return StorageKind::Dropper;
    if (donutWorldNameIs(name, "dispenser")) return StorageKind::Dispenser;
    if (donutWorldNameIs(name, "furnace")) return StorageKind::Furnace;
    if (donutWorldNameIs(name, "blast_furnace")) return StorageKind::Furnace;
    if (donutWorldNameIs(name, "smoker")) return StorageKind::Furnace;
    if (donutWorldNameIs(name, "brewing_stand")) return StorageKind::Other;
    if (donutWorldNameIs(name, "crafter")) return StorageKind::Other;
    if (donutWorldNameIs(name, "jukebox")) return StorageKind::Other;
    if (donutWorldNameIs(name, "lectern")) return StorageKind::Other;
    if (donutWorldNameIs(name, "decorated_pot")) return StorageKind::Other;
    if (donutWorldNameIs(name, "campfire")) return StorageKind::Other;
    if (donutWorldNameIs(name, "beehive")) return StorageKind::Other;
    if (donutWorldNameIs(name, "bee_nest")) return StorageKind::Other;
    return StorageKind::Other;
}

DonutSMP::FarmComponent DonutSMP::classifyFarmComponent(const std::string& name)
{
    if (donutWorldNameIs(name, "hopper")) return FarmComponent::Hopper;
    if (donutWorldNameIs(name, "chest") || donutWorldNameIs(name, "trapped_chest") ||
        donutWorldNameIs(name, "barrel") || donutWorldNameStartsWith(name, "shulker_box"))
        return FarmComponent::Chest;
    if (isWaterName(name)) return FarmComponent::Water;
    if (donutWorldNameIs(name, "piston") || donutWorldNameIs(name, "sticky_piston")) return FarmComponent::Piston;
    if (donutWorldNameIs(name, "observer")) return FarmComponent::Observer;
    if (donutWorldNameIs(name, "dispenser") || donutWorldNameIs(name, "dropper")) return FarmComponent::Dispenser;
    if (isRedstoneName(name)) return FarmComponent::Redstone;
    if (isCropName(name)) return FarmComponent::Crops;
    if (isSpawnerName(name)) return FarmComponent::MobSpawner;
    if (donutWorldNameIs(name, "nether_portal") || donutWorldNameIs(name, "end_portal")) return FarmComponent::NetherPortal;
    return FarmComponent::Other;
}

bool DonutSMP::isCropName(const std::string& name)
{
    static const char* crops[] = {
        "wheat", "wheat_stage0", "wheat_stage1", "wheat_stage2", "wheat_stage3", "wheat_stage4",
        "carrots", "potatoes", "beetroot", "beetroot_seeds", "sugar_cane", "bamboo",
        "cocoa", "melon", "pumpkin", "melon_stem", "pumpkin_stem", "torchflower_crop",
        "pitcher_crop", "nether_wart", "fungus", "crimson_fungus", "warped_fungus",
        "sweet_berry_bush", "glow_lichen", "lily_pad", "sea_pickle", "kelp"
    };
    for (const char* crop : crops)
    {
        if (donutWorldNameIs(name, crop)) return true;
    }
    // Carrots / potatoes / beetroot have growth stages like "carrots_stage0".
    static const char* staged[] = { "carrots_stage", "potatoes_stage", "beetroot_stage", "cocoa_stage", "nether_wart_stage" };
    for (const char* stage : staged)
    {
        if (donutWorldNameStartsWith(name, stage)) return true;
    }
    return false;
}

bool DonutSMP::isWaterName(const std::string& name)
{
    return donutWorldNameIs(name, "water") || donutWorldNameIs(name, "flowing_water");
}

bool DonutSMP::isRedstoneName(const std::string& name)
{
    static const char* redstone[] = {
        "redstone_torch", "redstone_wire", "redstone_block", "repeater",
        "comparator", "lever", "target", "note_block", "piston_arm_collision",
        "redstone_torch_burnout"
    };
    for (const char* r : redstone)
    {
        if (donutWorldNameIs(name, r)) return true;
    }
    return false;
}

bool DonutSMP::isSpawnerName(const std::string& name)
{
    return donutWorldNameIs(name, "mob_spawner") || donutWorldNameIs(name, "spawner");
}

std::vector<DonutSMP::FoundBlock> DonutSMP::scanBlocks(BlockSource* blockSource,
                                                      const glm::ivec3& center,
                                                      int radius,
                                                      bool (*filter)(const std::string&))
{
    std::vector<FoundBlock> found;
    if (!blockSource) return found;

    const int minY = blockSource->getBuildDepth();
    const int maxY = blockSource->getBuildHeight();

    for (int x = center.x - radius; x <= center.x + radius; x++)
    {
        for (int y = center.y - radius; y <= center.y + radius; y++)
        {
            if (y < minY || y >= maxY) continue;

            for (int z = center.z - radius; z <= center.z + radius; z++)
            {
                const glm::ivec3 pos(x, y, z);
                const Block* block = blockSource->getBlock(pos);
                if (!block || !block->mLegacy) continue;

                const int blockId = block->mLegacy->getBlockId();
                if (blockId == 0) continue;

                std::string name = donutWorldToLower(block->mLegacy->mName);
                if (name.empty()) continue;
                if (filter && !filter(name)) continue;

                FoundBlock fb;
                fb.pos = pos;
                fb.name = std::move(name);
                fb.blockId = blockId;
                found.push_back(std::move(fb));
            }
        }
    }

    return found;
}

std::vector<DonutSMP::FoundBlock> DonutSMP::scanChunk(BlockSource* blockSource,
                                                      int chunkX,
                                                      int chunkZ,
                                                      bool (*filter)(const std::string&))
{
    std::vector<FoundBlock> found;
    if (!blockSource) return found;

    const int minY = blockSource->getBuildDepth();
    const int maxY = blockSource->getBuildHeight();

    const int baseX = chunkX * 16;
    const int baseZ = chunkZ * 16;

    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            for (int y = minY; y < maxY; y++)
            {
                const glm::ivec3 pos(baseX + x, y, baseZ + z);
                const Block* block = blockSource->getBlock(pos);
                if (!block || !block->mLegacy) continue;

                const int blockId = block->mLegacy->getBlockId();
                if (blockId == 0) continue;

                std::string name = donutWorldToLower(block->mLegacy->mName);
                if (name.empty()) continue;
                if (filter && !filter(name)) continue;

                FoundBlock fb;
                fb.pos = pos;
                fb.name = std::move(name);
                fb.blockId = blockId;
                found.push_back(std::move(fb));
            }
        }
    }

    return found;
}

const char* DonutSMP::storageKindName(StorageKind kind)
{
    switch (kind)
    {
    case StorageKind::Chest: return "Chest";
    case StorageKind::TrappedChest: return "Trapped Chest";
    case StorageKind::EnderChest: return "Ender Chest";
    case StorageKind::Barrel: return "Barrel";
    case StorageKind::ShulkerBox: return "Shulker Box";
    case StorageKind::Bookshelf: return "Bookshelf";
    case StorageKind::Hopper: return "Hopper";
    case StorageKind::Dropper: return "Dropper";
    case StorageKind::Dispenser: return "Dispenser";
    case StorageKind::Furnace: return "Furnace";
    case StorageKind::Other:
    default: return "Container";
    }
}

const char* DonutSMP::farmComponentName(FarmComponent component)
{
    switch (component)
    {
    case FarmComponent::Hopper: return "Hopper";
    case FarmComponent::Chest: return "Storage";
    case FarmComponent::Water: return "Water";
    case FarmComponent::Piston: return "Piston";
    case FarmComponent::Observer: return "Observer";
    case FarmComponent::Dispenser: return "Dispenser";
    case FarmComponent::Redstone: return "Redstone";
    case FarmComponent::Crops: return "Crops";
    case FarmComponent::MobSpawner: return "Mob Spawner";
    case FarmComponent::NetherPortal: return "Portal";
    case FarmComponent::Other:
    default: return "Other";
    }
}
