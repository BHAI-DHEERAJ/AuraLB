#pragma once
//
// AuraLB - DonutSMP shared world scanning
//
// Helpers used by the DonutSMP modules that need to look at the blocks
// around the player: StorageDetector, FarmDetector, SpawnerESP and
// BaseFinder all share this so the block access logic only exists once.
//
// IMPORTANT - Bedrock API limitations
// ------------------------------------
// Everything in here works on data the client legitimately has:
//
//   * Blocks that are loaded (the client has the chunk data for them).
//   * Block *types* and positions.
//
// What this can NOT do, and what no client can do:
//
//   * Read the contents of a container (chest items) - the server owns that.
//   * See containers that are not loaded (outside the render distance).
//   * Know who placed a block or when.
//   * Detect a "hidden" base - one that is not loaded is invisible to us.
//
// The modules are explicit about this in their hover panels.
//

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <Utils/Structs.hpp>

namespace DonutSMP
{
    // The block names the modules care about, resolved once.
    //
    // Block names are used instead of numeric ids because names are stable
    // across game versions while numeric ids get shuffled between updates.
    namespace BlockNames
    {
        // --- Storage ---
        static const char* Chest = "chest";
        static const char* TrappedChest = "trapped_chest";
        static const char* EnderChest = "ender_chest";
        static const char* Barrel = "barrel";
        static const char* ShulkerBox = "shulker_box";
        static const char* Bookshelf = "bookshelf";
        static const char* Hopper = "hopper";
        static const char* Dropper = "dropper";
        static const char* Dispenser = "dispenser";
        static const char* Furnace = "furnace";
        static const char* BlastFurnace = "blast_furnace";
        static const char* Smoker = "smoker";
        static const char* BrewingStand = "brewing_stand";
        static const char* Crafter = "crafter";
        static const char* Jukebox = "jukebox";
        static const char* Lectern = "lectern";
        static const char* DecoratedPot = "decorated_pot";
        static const char* Campfire = "campfire";
        static const char* Beehive = "beehive";
        static const char* BeeNest = "bee_nest";

        // --- Farm / mechanism ---
        static const char* Piston = "piston";
        static const char* StickyPiston = "sticky_piston";
        static const char* Observer = "observer";
        static const char* RedstoneTorch = "redstone_torch";
        static const char* RedstoneWire = "redstone_wire";
        static const char* RedstoneBlock = "redstone_block";
        static const char* Repeater = "repeater";
        static const char* Comparator = "comparator";
        static const char* Lever = "lever";
        static const char* Target = "target";
        static const char* NoteBlock = "note_block";
        static const char* PistonArmCollision = "piston_arm_collision";

        // --- Water ---
        static const char* Water = "water";
        static const char* FlowingWater = "flowing_water";

        // --- Crops ---
        static const char* Wheat = "wheat";
        static const char* Carrots = "carrots";
        static const char* Potatoes = "potatoes";
        static const char* Beetroot = "beetroot";
        static const char* BeetrootSeeds = "beetroot_seeds";
        static const char* SugarCane = "sugar_cane";
        static const char* Bamboo = "bamboo";
        static const char* Cocoa = "cocoa";
        static const char* Melon = "melon";
        static const char* Pumpkin = "pumpkin";
        static const char* MelonStem = "melon_stem";
        static const char* PumpkinStem = "pumpkin_stem";
        static const char* WheatStage0 = "wheat_stage0";
        static const char* WheatStage1 = "wheat_stage1";
        static const char* WheatStage2 = "wheat_stage2";
        static const char* WheatStage3 = "wheat_stage3";
        static const char* WheatStage4 = "wheat_stage4";

        // --- Spawners ---
        static const char* MonsterSpawner = "mob_spawner";
        static const char* Spawner = "spawner";
    }

    // A single block found by a scanner.
    struct FoundBlock
    {
        glm::ivec3 pos = glm::ivec3(0, 0, 0);
        std::string name;      // lower cased block name
        int blockId = 0;        // legacy block id (0 = air)
        float distance = 0.f;   // distance from the player
    };

    // The kinds of storage the detector knows about.
    enum class StorageKind
    {
        Chest,
        TrappedChest,
        EnderChest,
        Barrel,
        ShulkerBox,
        Bookshelf,
        Hopper,
        Dropper,
        Dispenser,
        Furnace,
        Other
    };

    // The kinds of farm components the detector knows about.
    enum class FarmComponent
    {
        Hopper,
        Chest,
        Water,
        Piston,
        Observer,
        Dispenser,
        Redstone,
        Crops,
        MobSpawner,
        NetherPortal,
        Other
    };

    // Classifies a lower cased block name into a storage kind.
    StorageKind classifyStorage(const std::string& name);

    // Classifies a lower cased block name into a farm component.
    FarmComponent classifyFarmComponent(const std::string& name);

    // True when the name is a crop / plant that is farmed.
    bool isCropName(const std::string& name);

    // True when the name is a water block.
    bool isWaterName(const std::string& name);

    // True when the name is a redstone component.
    bool isRedstoneName(const std::string& name);

    // True when the name is a spawner.
    bool isSpawnerName(const std::string& name);

    // Scans the blocks in a cube of `radius` blocks around `center` and
    // returns every block whose name passes `filter`.
    //
    // This uses BlockSource::getBlock, which only returns data for loaded
    // chunks. Positions outside the loaded area simply return air and are
    // skipped.
    std::vector<FoundBlock> scanBlocks(BlockSource* blockSource,
                                        const glm::ivec3& center,
                                        int radius,
                                        bool (*filter)(const std::string&));

    // Scans a single chunk and returns the matching blocks.
    std::vector<FoundBlock> scanChunk(BlockSource* blockSource,
                                       int chunkX,
                                       int chunkZ,
                                       bool (*filter)(const std::string&));

    // A readable name for a storage kind.
    const char* storageKindName(StorageKind kind);

    // A readable name for a farm component.
    const char* farmComponentName(FarmComponent component);
}
