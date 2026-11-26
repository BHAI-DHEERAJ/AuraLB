#pragma once
//
// AuraLB - DonutSMP
//
// FarmDetector
//
// Looks for farm-like structures near the player and highlights them.
//
// How a farm is detected
// ----------------------
// A farm is not a single block, it is a *combination*. A hopper on its own is
// just a hopper. A hopper underneath a chest, fed by water, powered by a
// piston and watched by an observer is a farm.
//
// This module therefore looks for the classic component groups:
//
//   * Hopper chains   - hoppers pointing into each other / into a chest
//   * Water + chest   - a water stream running into a storage block
//   * Piston + observer - the classic observer/piston item farm
//   * Dispenser + chest  - a dispenser dropping items into storage
//   * Crop fields     - a large flat area of crops
//   * Mob farms       - a spawner with surrounding platforms / kill chambers
//
// Each detected group adds to a confidence score. The farm *type* is then
// *estimated* from the components that were found - the panel always labels
// the type as an estimate and separates "detected components" (facts) from
// "estimated type" (a guess).
//
// Bedrock API limits - please read
// --------------------------------
// Only loaded blocks are examined, and only their types and positions. The
// module cannot see farms that are not loaded, cannot know who owns them and
// cannot read any inventory. That is stated in the hover panel rather than
// glossed over.
//

#include <Features/Modules/Module.hpp>

#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>

class FarmDetector : public ModuleBase<FarmDetector>
{
public:
    // The estimated kind of farm.
    enum class FarmType
    {
        Unknown,
        HopperChain,
        MobFarm,
        CropFarm,
        WaterFarm,
        PistonFarm,
        StorageFarm
    };

    struct FarmSite
    {
        glm::ivec3 center = glm::ivec3(0, 0, 0);
        int chunkX = 0;
        int chunkZ = 0;

        // The confidence of the detection, 0 - 100.
        float confidence = 0.f;

        // The estimated farm type.
        FarmType type = FarmType::Unknown;

        // The components that were actually detected, with their counts.
        std::map<int, int> components;   // FarmComponent -> count

        // The number of distinct components that were found.
        int distinctComponents = 0;

        // The blocks that make up the detected group.
        std::vector<glm::ivec3> blockPositions;

        // How many blocks were analysed for this site.
        int analysedBlocks = 0;
    };

    FarmDetector() : ModuleBase("FarmDetector", "Detects farm-like structures and estimates what kind of farm they are",
                                 ModuleCategory::DonutSMP, 0, false) {
        addSettings(
            &mDetectHopperChains,
            &mDetectMobFarms,
            &mDetectCropFarms,
            &mDetectWaterFarms,
            &mDetectPistonFarms,
            &mDetectStorageFarms,
            &mRange,
            &mScanInterval,
            &mMaxBlocksPerTick,
            &mMinConfidence,
            &mRenderOverlay,
            &mRenderFill,
            &mRenderBorder,
            &mRenderHeight,
            &mShowComponents,
            &mShowCoordinates,
            &mShowConfidence,
            &mOpacity,
            &mChunkWidth,
            &mColorHopperFarm,
            &mColorMobFarm,
            &mColorCropFarm,
            &mColorWaterFarm,
            &mColorPistonFarm,
            &mColorStorageFarm,
            &mColorUnknown
        );

        mNames = {
            {Lowercase, "farmdetector"},
            {LowercaseSpaced, "farm detector"},
            {Normal, "FarmDetector"},
            {NormalSpaced, "Farm Detector"}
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
    // ---------------- Farm type filters ----------------
    BoolSetting mDetectHopperChains = BoolSetting("Hopper Chains", "Detects hopper chains that feed into storage", true);
    BoolSetting mDetectMobFarms = BoolSetting("Mob Farms", "Detects spawner based mob farms", true);
    BoolSetting mDetectCropFarms = BoolSetting("Crop Farms", "Detects crop fields", true);
    BoolSetting mDetectWaterFarms = BoolSetting("Water Farms", "Detects water based farms", true);
    BoolSetting mDetectPistonFarms = BoolSetting("Piston Farms", "Detects piston and observer based farms", true);
    BoolSetting mDetectStorageFarms = BoolSetting("Storage Farms", "Detects dense storage areas that act as a farm output", true);

    // ---------------- Range / scanning ----------------
    NumberSetting mRange = NumberSetting("Range", "How far around the player farms are detected", 32.f, 8.f, 96.f, 1.f);
    NumberSetting mScanInterval = NumberSetting("Scan Interval", "Milliseconds between scans", 600.f, 100.f, 5000.f, 50.f);
    NumberSetting mMaxBlocksPerTick = NumberSetting("Blocks / Tick", "Maximum number of blocks scanned per tick", 900.f, 50.f, 12000.f, 50.f);
    NumberSetting mMinConfidence = NumberSetting("Min Confidence", "Minimum confidence a farm needs before it is highlighted", 35.f, 0.f, 100.f, 1.f);

    // ---------------- Rendering ----------------
    BoolSetting mRenderOverlay = BoolSetting("Render Overlay", "Renders the farm highlights", true);
    BoolSetting mRenderFill = BoolSetting("Render Fill", "Fills the highlighted farm area", true);
    BoolSetting mRenderBorder = BoolSetting("Render Border", "Draws a border around the highlighted farm area", true);
    NumberSetting mRenderHeight = NumberSetting("Render Height", "Height of the highlight in blocks", 1.f, 1.f, 320.f, 1.f);
    BoolSetting mShowComponents = BoolSetting("Show Components", "Shows the detected components when hovering over a farm", true);
    BoolSetting mShowCoordinates = BoolSetting("Show Coordinates", "Shows the coordinates of the farm", true);
    BoolSetting mShowConfidence = BoolSetting("Show Confidence", "Shows the confidence percentage of the farm", true);
    NumberSetting mOpacity = NumberSetting("Opacity", "Opacity of the farm highlight", 0.3f, 0.f, 1.f, 0.01f);
    NumberSetting mChunkWidth = NumberSetting("Border Width", "Line width of the farm border", 1.5f, 0.5f, 6.f, 0.1f);

    // ---------------- Colours ----------------
    ColorSetting mColorHopperFarm = ColorSetting("Hopper Farm Colour", "Colour used for hopper chain farms", 0.4f, 0.8f, 1.f, 1.f);
    ColorSetting mColorMobFarm = ColorSetting("Mob Farm Colour", "Colour used for mob farms", 0.9f, 0.35f, 0.85f, 1.f);
    ColorSetting mColorCropFarm = ColorSetting("Crop Farm Colour", "Colour used for crop farms", 0.45f, 0.9f, 0.4f, 1.f);
    ColorSetting mColorWaterFarm = ColorSetting("Water Farm Colour", "Colour used for water farms", 0.35f, 0.7f, 1.f, 1.f);
    ColorSetting mColorPistonFarm = ColorSetting("Piston Farm Colour", "Colour used for piston farms", 1.f, 0.65f, 0.25f, 1.f);
    ColorSetting mColorStorageFarm = ColorSetting("Storage Farm Colour", "Colour used for storage farms", 0.95f, 0.8f, 0.3f, 1.f);
    ColorSetting mColorUnknown = ColorSetting("Unknown Colour", "Colour used when the farm type could not be estimated", 0.7f, 0.7f, 0.75f, 1.f);

    // ---------------- Runtime ----------------
    std::vector<FarmSite> mFarms;
    mutable std::mutex mFarmMutex;

    // The chunk that is currently being scanned.
    int mScanChunkX = 0;
    int mScanChunkZ = 0;
    int mScanIndex = 0;
    bool mHasScanTarget = false;
    std::chrono::steady_clock::time_point mLastScan = {};

    void scan();
    void advanceScanCursor(int playerChunkX, int playerChunkZ, int radius);
    FarmType estimateType(const std::map<int, int>& components, bool& isCropFarm, bool& isMobFarm) const;
    float computeConfidence(const std::map<int, int>& components) const;
    ImColor colorFor(FarmType type) const;
    const char* typeName(FarmType type) const;
    bool isTypeEnabled(FarmType type) const;
    void renderFarms();
    void renderTooltip(const FarmSite& site);
};
