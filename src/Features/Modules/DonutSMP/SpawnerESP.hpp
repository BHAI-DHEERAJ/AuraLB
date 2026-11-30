#pragma once
//
// AuraLB - DonutSMP
//
// SpawnerESP
//
// Highlights mob spawners near the player so you can find them (and the
// farms that are built around them) quickly.
//
// Bedrock API limits - please read
// --------------------------------
// A mob spawner stores the mob type it spawns in its block entity data
// (server side NBT). This client has no access to that data:
//
//   * The spawner BLOCK and its POSITION are known, and are what this module
//     uses.
//   * The mob type (zombie / skeleton / cow / ...) is NOT readable through
//     the APIs available here, so the panel does not claim to know it.
//   * The spawner's current cooldown and spawn count are also server side
//     and are not read.
//
// Instead of pretending, the panel shows what is genuinely known and lists
// the spawner exactly as it was found in the world data.
//
// On top of the spawner itself the module also highlights the blocks that
// usually make up the spawner platform and the surrounding farm, because
// those are block types the client can actually see.
//

#include <Features/Modules/Module.hpp>

#include <chrono>
#include <mutex>
#include <string>
#include <vector>

class SpawnerESP : public ModuleBase<SpawnerESP>
{
public:
    SpawnerESP() : ModuleBase("SpawnerESP", "Highlights mob spawners and the farm blocks around them",
                              ModuleCategory::DonutSMP, 0, false) {
        addSettings(
            &mShowSpawners,
            &mShowPlatformBlocks,
            &mShowFarmBlocks,
            &mRange,
            &mScanInterval,
            &mRenderBoxes,
            &mRenderFilled,
            &mShowInfo,
            &mShowCoordinates,
            &mShowDistance,
            &mMaxLabels,
            &mHideFarLabels,
            &mLabelDistance,
            &mOutlineThickness,
            &mOpacity,
            &mColorSpawner,
            &mColorPlatform,
            &mColorFarm
        );

        mNames = {
            {Lowercase, "spawnersp"},
            {LowercaseSpaced, "spawner esp"},
            {Normal, "SpawnerESP"},
            {NormalSpaced, "Spawner ESP"}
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
    // ---------------- What to show ----------------
    BoolSetting mShowSpawners = BoolSetting("Spawners", "Highlights the mob spawner blocks", true);
    BoolSetting mShowPlatformBlocks = BoolSetting("Platform Blocks", "Highlights the blocks the spawner sits on", true);
    BoolSetting mShowFarmBlocks = BoolSetting("Farm Blocks", "Highlights farm blocks around the spawner", true);

    // ---------------- Range / scanning ----------------
    NumberSetting mRange = NumberSetting("Range", "How far around the player spawners are detected", 48.f, 8.f, 128.f, 1.f);
    NumberSetting mScanInterval = NumberSetting("Scan Interval", "Milliseconds between scans", 500.f, 100.f, 5000.f, 50.f);

    // ---------------- Rendering ----------------
    BoolSetting mRenderBoxes = BoolSetting("Render Boxes", "Draws an outline around every detected block", true);
    BoolSetting mRenderFilled = BoolSetting("Render Filled", "Fills the detected blocks", false);
    BoolSetting mShowInfo = BoolSetting("Show Info", "Shows the spawner details when hovering over one", true);
    BoolSetting mShowCoordinates = BoolSetting("Show Coordinates", "Shows the coordinates of the block", true);
    BoolSetting mShowDistance = BoolSetting("Show Distance", "Shows the distance to the block", true);

    // A label on every spawner turns the screen into a wall of text, which
    // is hard to read and very obvious to other players.
    NumberSetting mMaxLabels = NumberSetting("Max Labels", "How many spawners may show a label at once. 0 means no limit", 8.f, 0.f, 100.f, 1.f);
    BoolSetting mHideFarLabels = BoolSetting("Hide Far Labels", "Only shows a label when the spawner is close by", true);
    NumberSetting mLabelDistance = NumberSetting("Label Distance", "How far away a spawner may be before its label is hidden", 24.f, 1.f, 128.f, 1.f);
    NumberSetting mOutlineThickness = NumberSetting("Outline Thickness", "Line width of the outline", 1.5f, 0.5f, 6.f, 0.1f);
    NumberSetting mOpacity = NumberSetting("Opacity", "Opacity of the outline", 0.9f, 0.f, 1.f, 0.01f);

    // ---------------- Colours ----------------
    ColorSetting mColorSpawner = ColorSetting("Spawner Colour", "Colour used for mob spawners", 1.f, 0.3f, 0.3f, 1.f);
    ColorSetting mColorPlatform = ColorSetting("Platform Colour", "Colour used for the platform blocks under a spawner", 0.7f, 0.7f, 0.75f, 1.f);
    ColorSetting mColorFarm = ColorSetting("Farm Colour", "Colour used for the farm blocks around a spawner", 0.95f, 0.65f, 0.3f, 1.f);

    // ---------------- Runtime ----------------
    enum class EntryKind
    {
        Spawner,
        Platform,
        Farm
    };

    struct Entry
    {
        glm::ivec3 pos = glm::ivec3(0, 0, 0);
        std::string name;
        EntryKind kind = EntryKind::Spawner;
        float distance = 0.f;
        // Only set for spawner entries - the spawner this block belongs to.
        glm::ivec3 spawnerPos = glm::ivec3(0, 0, 0);
    };

    std::vector<Entry> mEntries;
    mutable std::mutex mEntryMutex;

    std::chrono::steady_clock::time_point mLastScan = {};

    void scan();
    void renderEntries();
    void renderTooltip(const Entry& entry);
};
