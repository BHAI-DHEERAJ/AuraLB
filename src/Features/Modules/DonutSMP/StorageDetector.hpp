#pragma once
//
// AuraLB - DonutSMP
//
// StorageDetector
//
// Finds storage and farm-mechanism blocks near the player and highlights
// them, so you can see where somebody is storing their stuff.
//
// What it detects
// ---------------
//   Storage : chest, trapped chest, ender chest, barrel, shulker box,
//             bookshelf, hopper, dropper, dispenser, furnace, brewing stand,
//             crafter, jukebox, lectern, decorated pot, campfire, beehive.
//   Farm    : the mechanism blocks that move items around - hopper, piston,
//             observer, dispenser, dropper and the redstone parts.
//
// Bedrock API limits - please read
// --------------------------------
// This module only ever looks at block *types* and *positions* of blocks that
// are loaded in the client. That means:
//
//   * It CANNOT read what is inside a chest. The inventory lives on the
//     server and is never sent to the client.
//   * It CANNOT see containers that are not loaded (outside of the client's
//     render distance).
//   * It CANNOT know who owns a container or when it was placed.
//
// The hover panel states this explicitly instead of pretending it knows more.
//
// Performance
// -----------
// Scanning is done in slices rather than as one big cube: the module walks
// the Y axis in bands and only scans a limited number of blocks per tick.
// That keeps the frame time low no matter how large the range is set to.
//

#include <Features/Modules/Module.hpp>

#include "DonutSMPWorld.hpp"
#include "DonutSMPUtils.hpp"

#include <chrono>
#include <mutex>
#include <string>
#include <vector>

class StorageDetector : public ModuleBase<StorageDetector>
{
public:
    StorageDetector() : ModuleBase("StorageDetector", "Finds and highlights storage and farm mechanism blocks nearby",
                                    ModuleCategory::DonutSMP, 0, false) {
        addSettings(
            &mDetectChests,
            &mDetectTrappedChests,
            &mDetectEnderChests,
            &mDetectBarrels,
            &mDetectShulkerBoxes,
            &mDetectBookshelves,
            &mDetectHoppers,
            &mDetectDispensers,
            &mDetectDroppers,
            &mDetectFurnaces,
            &mDetectOtherContainers,
            &mDetectFarmBlocks,
            &mDetectMachines,
            &mDetectUtility,
            &mDetectRedstone,
            &mDetectSpawners,
            &mRange,
            &mScanInterval,
            &mMaxBlocksPerTick,
            &mRenderBoxes,
            &mRenderFilled,
            &mShowName,
            &mMaxLabels,
            &mMergeNearby,
            &mShowCoordinates,
            &mShowDistance,
            &mOutlineThickness,
            &mOpacity,
            &mColorChest,
            &mColorTrappedChest,
            &mColorEnderChest,
            &mColorBarrel,
            &mColorShulkerBox,
            &mColorBookshelf,
            &mColorHopper,
            &mColorDispenser,
            &mColorDropper,
            &mColorFurnace,
            &mColorOther,
            &mColorFarm,
            &mColorMachine,
            &mColorUtility,
            &mColorRedstone,
            &mColorSpawner
        );

        mNames = {
            {Lowercase, "storagedetector"},
            {LowercaseSpaced, "storage detector"},
            {Normal, "StorageDetector"},
            {NormalSpaced, "Storage Detector"}
        };
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onRenderEvent(class RenderEvent& event);

    std::string getSettingDisplay() override {
        return "Scan";
    }

private:
    // ---------------- Type filters ----------------
    BoolSetting mDetectChests = BoolSetting("Chests", "Detects regular chests", true);
    BoolSetting mDetectTrappedChests = BoolSetting("Trapped Chests", "Detects trapped chests", true);
    BoolSetting mDetectEnderChests = BoolSetting("Ender Chests", "Detects ender chests", true);
    BoolSetting mDetectBarrels = BoolSetting("Barrels", "Detects barrels", true);
    BoolSetting mDetectShulkerBoxes = BoolSetting("Shulker Boxes", "Detects shulker boxes", true);
    BoolSetting mDetectBookshelves = BoolSetting("Bookshelves", "Detects bookshelves", true);
    BoolSetting mDetectHoppers = BoolSetting("Hoppers", "Detects hoppers", true);
    BoolSetting mDetectDispensers = BoolSetting("Dispensers", "Detects dispensers", true);
    BoolSetting mDetectDroppers = BoolSetting("Droppers", "Detects droppers", true);
    BoolSetting mDetectFurnaces = BoolSetting("Furnaces", "Detects furnaces, blast furnaces and smokers", true);
    BoolSetting mDetectOtherContainers = BoolSetting("Other Containers", "Detects brewing stands, crafters, jukeboxes, lecterns, pots, campfires and beehives", true);
    BoolSetting mDetectFarmBlocks = BoolSetting("Farm Blocks", "Detects farm mechanism blocks such as pistons, observers and redstone parts", true);
    BoolSetting mDetectMachines = BoolSetting("Machines", "Detects furnaces, brewing stands, crafters, beacons and other machines", true);
    BoolSetting mDetectUtility = BoolSetting("Utility Blocks", "Detects enchanting tables, anvils, cauldrons, lecterns and other utility blocks", true);
    BoolSetting mDetectRedstone = BoolSetting("Redstone", "Detects pistons, observers, repeaters and other redstone parts", true);
    BoolSetting mDetectSpawners = BoolSetting("Spawners", "Detects mob spawners", true);

    // ---------------- Range / scanning ----------------
    NumberSetting mRange = NumberSetting("Range", "How far around the player blocks are detected", 24.f, 4.f, 64.f, 1.f);
    NumberSetting mScanInterval = NumberSetting("Scan Interval", "Milliseconds between scans", 400.f, 100.f, 5000.f, 50.f);
    NumberSetting mMaxBlocksPerTick = NumberSetting("Blocks / Tick", "Maximum number of blocks scanned per tick", 600.f, 50.f, 8000.f, 50.f);

    // ---------------- Rendering ----------------
    BoolSetting mRenderBoxes = BoolSetting("Render Boxes", "Draws an outline around every detected block", true);
    BoolSetting mRenderFilled = BoolSetting("Render Filled", "Fills the detected blocks", false);
    BoolSetting mShowName = BoolSetting("Show Name", "Shows the name of the block above it", true);
    BoolSetting mShowCoordinates = BoolSetting("Show Coordinates", "Shows the coordinates of the block", true);
    BoolSetting mShowDistance = BoolSetting("Show Distance", "Shows the distance to the block", true);
    NumberSetting mOutlineThickness = NumberSetting("Outline Thickness", "Line width of the outline", 1.5f, 0.5f, 6.f, 0.1f);
    NumberSetting mOpacity = NumberSetting("Opacity", "Opacity of the outline", 0.9f, 0.f, 1.f, 0.01f);

    // ---------------- Subtlety ----------------------------------------------
    // A lot of blocks at once makes the overlay very obvious to other
    // players, because it covers a big part of the screen. These settings
    // keep it readable for you without being a wall of boxes.

    NumberSetting mMaxLabels = NumberSetting("Max Labels", "How many blocks may show a text label at once. 0 means no limit", 12.f, 0.f, 200.f, 1.f);
    NumberSetting mMergeNearby = NumberSetting("Merge Nearby", "Blocks closer together than this many blocks are drawn as one box. 0 turns merging off", 2.f, 0.f, 16.f, 0.5f);
    BoolSetting mHideFarLabels = BoolSetting("Hide Far Labels", "Only shows a label when the block is close by", true);
    NumberSetting mLabelDistance = NumberSetting("Label Distance", "How far away a block may be before its label is hidden", 16.f, 1.f, 64.f, 1.f);
    BoolSetting mSortByDistance = BoolSetting("Sort By Distance", "Labels the closest blocks first, so the ones that matter stay visible", true);
    BoolSetting mOnlyShowLabels = BoolSetting("Only Highlighted", "Only draws the blocks that are highlighted, instead of every detected block", false);

    // ---------------- Colours ----------------
    ColorSetting mColorChest = ColorSetting("Chest Colour", "Colour used for chests", 0.95f, 0.75f, 0.2f, 1.f);
    ColorSetting mColorTrappedChest = ColorSetting("Trapped Chest Colour", "Colour used for trapped chests", 1.f, 0.45f, 0.2f, 1.f);
    ColorSetting mColorEnderChest = ColorSetting("Ender Chest Colour", "Colour used for ender chests", 0.35f, 0.85f, 0.35f, 1.f);
    ColorSetting mColorBarrel = ColorSetting("Barrel Colour", "Colour used for barrels", 0.75f, 0.55f, 0.35f, 1.f);
    ColorSetting mColorShulkerBox = ColorSetting("Shulker Colour", "Colour used for shulker boxes", 0.8f, 0.45f, 0.85f, 1.f);
    ColorSetting mColorBookshelf = ColorSetting("Bookshelf Colour", "Colour used for bookshelves", 0.85f, 0.65f, 0.4f, 1.f);
    ColorSetting mColorHopper = ColorSetting("Hopper Colour", "Colour used for hoppers", 0.4f, 0.55f, 0.7f, 1.f);
    ColorSetting mColorDispenser = ColorSetting("Dispenser Colour", "Colour used for dispensers", 0.55f, 0.7f, 0.95f, 1.f);
    ColorSetting mColorDropper = ColorSetting("Dropper Colour", "Colour used for droppers", 0.45f, 0.8f, 0.9f, 1.f);
    ColorSetting mColorFurnace = ColorSetting("Furnace Colour", "Colour used for furnaces", 0.7f, 0.7f, 0.7f, 1.f);
    ColorSetting mColorOther = ColorSetting("Other Colour", "Colour used for other containers", 0.65f, 0.65f, 0.7f, 1.f);
    ColorSetting mColorFarm = ColorSetting("Farm Block Colour", "Colour used for farm mechanism blocks", 0.55f, 0.9f, 0.95f, 1.f);
    ColorSetting mColorMachine = ColorSetting("Machine Colour", "Colour used for furnaces, brewing stands and other machines", 0.75f, 0.6f, 0.9f, 1.f);
    ColorSetting mColorUtility = ColorSetting("Utility Colour", "Colour used for enchanting tables, anvils and other utility blocks", 0.95f, 0.85f, 0.55f, 1.f);
    ColorSetting mColorRedstone = ColorSetting("Redstone Colour", "Colour used for pistons, observers and other redstone parts", 0.95f, 0.4f, 0.4f, 1.f);
    ColorSetting mColorSpawner = ColorSetting("Spawner Colour", "Colour used for mob spawners", 0.5f, 0.4f, 0.85f, 1.f);

    // ---------------- Runtime ----------------
    struct Entry
    {
        glm::ivec3 pos = glm::ivec3(0, 0, 0);
        std::string name;
        int storageKind = 0;   // StorageKind
        int category = 0;      // DonutSMP::BlockCategory
        bool isFarmBlock = false;
        float distance = 0.f;
    };

    std::vector<Entry> mEntries;
    std::mutex mEntryMutex;

    // The scan cursor. The module walks the Y axis in bands so that a big
    // range does not stall the game.
    int mScanY = 0;
    bool mHasScanStart = false;
    std::chrono::steady_clock::time_point mLastScan = {};

    void scan();
    bool isEnabledFor(const std::string& name) const;
    DonutSMP::StorageKind storageKindFor(const std::string& name) const;
    bool isFarmBlock(const std::string& name) const;
    ImColor colorFor(const Entry& entry) const;
    void renderEntries();

    // Returns true when the block is in a category that is switched on.
    bool isCategoryEnabled(DonutSMP::BlockCategory category, const std::string& name) const;

    // Groups the blocks that sit close together into a single box, so that a
    // row of chests does not turn into a wall of separate outlines.
    struct MergeGroup
    {
        glm::ivec3 min = glm::ivec3(0, 0, 0);
        glm::ivec3 max = glm::ivec3(0, 0, 0);
        int count = 0;
        ImColor color;
    };
    std::vector<MergeGroup> buildMergeGroups(const std::vector<Entry>& entries) const;
};
