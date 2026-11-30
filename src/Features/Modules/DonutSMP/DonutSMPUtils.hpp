#pragma once
//
// AuraLB - DonutSMP shared helpers
//
// Small utilities that the DonutSMP modules share: block identification and
// world <-> screen projection. Keeping them here means a future DonutSMP
// module (ChunkVisualizer, StorageDetector, ...) can be added without
// duplicating any of this.
//
// Block detection is done by *name* (BlockLegacy::mName) instead of by
// numeric block id. Names are stable across game versions while numeric ids
// get shuffled between updates, and the rest of the client already relies on
// name matching (see ChestAura's `mName.contains("chest")`).
//

#pragma once

#include <string>
#include <vector>

#include <Utils/Structs.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>

namespace DonutSMP
{
    // Returns the legacy block id of the block at the given position, or Air
    // when the position is not loaded / not a block.
    int getBlockIdAt(BlockSource* blockSource, const glm::ivec3& pos);

    // Lower cased block name of the block at the given position.
    // Returns an empty string when the position is not loaded.
    std::string getBlockNameAt(BlockSource* blockSource, const glm::ivec3& pos);

    // --- Block classification -------------------------------------------------
    // All of these take the (lower cased) block name.

    // The category a block belongs to. This is what decides which colour a
    // block is drawn in and which group it is counted under.
    enum class BlockCategory
    {
        None,
        Storage,     // chests, barrels, shulkers, chests of every kind
        Machine,     // furnaces, brewing stands, crafters, dispensers
        Utility,     // enchanting tables, anvils, cauldrons, lecterns
        Redstone,    // pistons, observers, repeaters, comparators
        Spawner,     // mob spawners and spawn eggs
        Farm,        // the mechanism blocks of a farm
        Other        // anything else that was detected
    };

    // Containers / storage: chest, trapped_chest, ender_chest, barrel,
    // shulker_box, ...
    bool isContainerBlockName(const std::string& name);

    // Ores: coal_ore, iron_ore, diamond_ore, deepslate_*_ore, ...
    bool isOreBlockName(const std::string& name);

    // Amethyst geode parts: amethyst_block, tinted_amethyst_block,
    // budding_amethyst, amethyst_cluster.
    bool isAmethystBlockName(const std::string& name);

    // True when the name looks like a player placed "structure" block, i.e.
    // blocks that make a base look built rather than naturally generated:
    // smooth_stone, quartz_block, glass, bricks, stone_bricks, polished_*,
    // nether_bricks, obsidian, crafting_table, furnace, ...
    bool isManmadeBlockName(const std::string& name);

    // True for blocks that are commonly used to wall off a base (obsidian,
    // bedrock, netherrack, end_stone, barrier, glass, iron_bars, chests).
    bool isDefensiveBlockName(const std::string& name);

    // True for blocks that hold player activity (furnace, brewing_stand,
    // enchanting_table, anvil, cauldron, lectern, jukebox, ...).
    bool isActivityBlockName(const std::string& name);

    // Classifies a lower cased block name into the category it belongs to.
    // This is the single place that decides what a block is, so that every
    // DonutSMP module agrees on it.
    BlockCategory classifyBlockName(const std::string& name);

    // A human readable name for a block, used by the hover panels.
    std::string prettifyBlockName(const std::string& name);

    // Projects a world position to screen space. Returns false when the point
    // is behind the camera.
    bool worldToScreen(const glm::vec3& pos, ImVec2& screenPos);
}
