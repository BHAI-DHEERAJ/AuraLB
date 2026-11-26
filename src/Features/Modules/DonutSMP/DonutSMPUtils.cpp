//
// AuraLB - DonutSMP shared helpers
//

#include "DonutSMPUtils.hpp"

#include <algorithm>
#include <cctype>

#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    std::string donutUtilsToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

    bool donutUtilsContainsAny(const std::string& haystack, std::initializer_list<const char*> needles)
    {
        for (const char* needle : needles)
        {
            if (haystack.find(needle) != std::string::npos) return true;
        }
        return false;
    }
}

int DonutSMP::getBlockIdAt(BlockSource* blockSource, const glm::ivec3& pos)
{
    if (!blockSource) return 0;
    const Block* block = blockSource->getBlock(pos);
    if (!block || !block->mLegacy) return 0;
    return block->mLegacy->getBlockId();
}

std::string DonutSMP::getBlockNameAt(BlockSource* blockSource, const glm::ivec3& pos)
{
    if (!blockSource) return "";
    const Block* block = blockSource->getBlock(pos);
    if (!block || !block->mLegacy) return "";
    return donutUtilsToLower(block->mLegacy->mName);
}

bool DonutSMP::isContainerBlockName(const std::string& name)
{
    return donutUtilsContainsAny(name, {
        "chest",
        "barrel",
        "shulker_box",
        "hopper",
        "furnace",
        "blast_furnace",
        "smoker",
        "dropper",
        "dispenser",
        "brewing_stand",
        "beacon",
        "crafter"
    });
}

bool DonutSMP::isOreBlockName(const std::string& name)
{
    if (name.find("_ore") == std::string::npos) return false;
    // Raw ores are not interesting for base detection.
    if (name.find("raw_") != std::string::npos) return false;
    return true;
}

bool DonutSMP::isAmethystBlockName(const std::string& name)
{
    return name.find("amethyst") != std::string::npos;
}

bool DonutSMP::isManmadeBlockName(const std::string& name)
{
    return donutUtilsContainsAny(name, {
        "smooth_stone",
        "quartz_block",
        "polished_",
        "stone_brick",
        "bricks",
        "nether_brick",
        "deepslate_brick",
        "deepslate_tile",
        "glass",
        "obsidian",
        "crafting_table",
        "anvil",
        "enchanting_table",
        "cauldron",
        "hopper",
        "piston",
        "sticky_piston",
        "observer",
        "dispens",
        "dropper",
        "ladder",
        "fence",
        "wall",
        "slab",
        "stairs",
        "carpet",
        "wool",
        "concrete",
        "terracotta",
        "banner",
        "lantern",
        "torch",
        "lever",
        "button",
        "redstone",
        "repeater",
        "comparator",
        "target",
        "jukebox",
        "lectern",
        "barrel",
        "shulker_box",
        "chest",
        "furnace",
        "blast_furnace",
        "smoker",
        "bed",
        "bookshelf",
        "candle",
        "flower_pot",
        "beacon"
    });
}

bool DonutSMP::isDefensiveBlockName(const std::string& name)
{
    return donutUtilsContainsAny(name, {
        "obsidian",
        "bedrock",
        "barrier",
        "netherrack",
        "end_stone",
        "iron_bars",
        "glass",
        "chest",
        "ladder",
        "nether_brick",
        "cobblestone_wall"
    });
}

bool DonutSMP::isActivityBlockName(const std::string& name)
{
    return donutUtilsContainsAny(name, {
        "furnace",
        "brewing_stand",
        "enchanting_table",
        "anvil",
        "cauldron",
        "lectern",
        "jukebox",
        "campfire",
        "bell",
        "candle",
        "beacon",
        "respawn_anchor",
        "shulker_box"
    });
}

std::string DonutSMP::prettifyBlockName(const std::string& name)
{
    if (name.empty()) return "Unknown";

    std::string result;
    bool capitalizeNext = true;
    for (char c : name)
    {
        if (c == '_')
        {
            result += ' ';
            capitalizeNext = true;
            continue;
        }
        result += capitalizeNext ? static_cast<char>(std::toupper(c)) : c;
        capitalizeNext = false;
    }
    return result;
}

bool DonutSMP::worldToScreen(const glm::vec3& pos, ImVec2& screenPos)
{
    return RenderUtils::worldToScreen(pos, screenPos);
}
