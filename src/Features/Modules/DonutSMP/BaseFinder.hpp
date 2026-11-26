#pragma once
//
// AuraLB - DonutSMP
//
// BaseFinder
//
// Scans loaded chunks for block distributions that look player-made rather
// than naturally generated, and highlights the chunks that look interesting.
//
// Design notes / how the scoring works
// ------------------------------------
// No single indicator is treated as proof. A chunk is scored from a set of
// independent signals, each of which contributes a bounded amount:
//
//   * storage signal     - containers (chest/barrel/shulker) in one chunk
//   * activity signal    - work blocks (furnace/anvil/brew stand/...)
//   * manmade signal     - lots of built blocks (smooth stone, bricks, glass)
//   * defensive signal   - obsidian / bedrock walls, a classic base shell
//   * ore signal         - ores inside the chunk (a mining base)
//   * geode signal       - amethyst geodes (see below)
//   * pattern signal     - structural shapes (a rectangle of a block type)
//
// The geode is explicitly *one* signal and not proof of a player. A small
// low level geode is a natural generation feature and scores almost nothing.
// A large / high level geode may indicate a player has been living near it
// for a while, so it contributes more - but it still only ever adds to the
// score, it never decides the outcome on its own.
//
// The resulting score is mapped to a confidence tier which drives the colour
// of the chunk highlight:
//
//   green  (low)  -> orange (high)
//   yellow (moderate) -> red   (very high)
//
// The hover panel always labels the result as an *estimate*, lists which
// signals fired and shows the raw counts, so the user can judge it themselves.
//

#include <Features/Modules/Module.hpp>

#include <array>
#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class BaseFinder : public ModuleBase<BaseFinder>
{
public:
    // How sure we are that a chunk contains an interesting base.
    enum class Confidence {
        Low,        // green
        Moderate,   // yellow
        High,       // orange
        VeryHigh    // red
    };

    // The independent signals a chunk can fire.
    enum class Signal {
        Storage,     // containers
        Activity,    // work blocks
        Manmade,     // built blocks
        Defensive,   // base walls
        Ore,         // mined ores
        Geode,       // amethyst geodes
        Pattern      // structural shapes
    };

    struct ChunkData {
        // The chunk coordinates.
        int chunkX = 0;
        int chunkZ = 0;

        // Raw counts collected while scanning.
        int containerCount = 0;
        int activityCount = 0;
        int manmadeCount = 0;
        int defensiveCount = 0;
        int oreCount = 0;
        int amethystCount = 0;
        int buddingAmethystCount = 0;
        int patternCount = 0;

        // Highest geode "level" seen in this chunk (0 = none).
        int geodeLevel = 0;

        // The score and the signals that produced it.
        float score = 0.f;
        std::vector<Signal> firedSignals;

        // Names of the interesting blocks that were found.
        std::map<std::string, int> interestingBlocks;

        // When this chunk was last scanned.
        std::chrono::steady_clock::time_point lastScan = {};
    };

    BaseFinder() : ModuleBase("BaseFinder", "Finds likely player bases by scanning chunks for suspicious block distributions",
                              ModuleCategory::DonutSMP, 0, false) {
        addSettings(
            &mEnabledFilters,
            &mDetectStorage,
            &mDetectActivity,
            &mDetectManmade,
            &mDetectDefensive,
            &mDetectOres,
            &mDetectGeodes,
            &mDetectPatterns,
            &mMinScore,
            &mScanRadius,
            &mScanInterval,
            &mMaxChunksPerTick,
            &mRenderOverlay,
            &mRenderFill,
            &mRenderBorder,
            &mRenderHeight,
            &mShowTooltip,
            &mTooltipDelay,
            &mOpacity,
            &mChunkWidth,
            &mConfidenceLow,
            &mConfidenceModerate,
            &mConfidenceHigh,
            &mConfidenceVeryHigh
        );

        mNames = {
            {Lowercase, "basefinder"},
            {LowercaseSpaced, "base finder"},
            {Normal, "BaseFinder"},
            {NormalSpaced, "Base Finder"}
        };
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onRenderEvent(class RenderEvent& event);
    void onBlockChangedEvent(class BlockChangedEvent& event);

    std::string getSettingDisplay() override {
        return "Scan";
    }

    // Lets other DonutSMP modules (FarmDetector) read the chunk analysis
    // that BaseFinder already does, so the world does not have to be scanned
    // twice.
    struct ChunkSummary
    {
        int chunkX = 0;
        int chunkZ = 0;
        float score = 0.f;
        int containerCount = 0;
        int activityCount = 0;
        int defensiveCount = 0;
        int oreCount = 0;
        int patternCount = 0;
    };

    // Returns the analysed chunks. Empty when BaseFinder is disabled.
    std::vector<ChunkSummary> getChunkSummaries() const;

private:
    // ---------------- Settings ----------------
    BoolSetting mEnabledFilters = BoolSetting("Enabled Filters", "Master switch for the individual detection filters", true);
    BoolSetting mDetectStorage = BoolSetting("Detect Storage", "Detects containers such as chests, barrels and shulkers", true);
    BoolSetting mDetectActivity = BoolSetting("Detect Activity", "Detects work blocks such as furnaces, anvils and brewing stands", true);
    BoolSetting mDetectManmade = BoolSetting("Detect Manmade", "Detects large amounts of built blocks", true);
    BoolSetting mDetectDefensive = BoolSetting("Detect Defensive", "Detects base shells such as obsidian or bedrock walls", true);
    BoolSetting mDetectOres = BoolSetting("Detect Ores", "Detects ores which may indicate a mining base", true);
    BoolSetting mDetectGeodes = BoolSetting("Detect Geodes", "Detects amethyst geodes as a (weak) signal", true);
    BoolSetting mDetectPatterns = BoolSetting("Detect Patterns", "Detects structural patterns such as rectangular walls", true);

    NumberSetting mMinScore = NumberSetting("Min Score", "Minimum score a chunk needs before it is highlighted", 25.f, 0.f, 100.f, 1.f);
    NumberSetting mScanRadius = NumberSetting("Scan Radius", "How many chunks around the player are scanned", 6.f, 1.f, 16.f, 1.f);
    NumberSetting mScanInterval = NumberSetting("Scan Interval", "Milliseconds between scans of the same chunk", 800.f, 100.f, 5000.f, 50.f);
    NumberSetting mMaxChunksPerTick = NumberSetting("Chunks / Tick", "Maximum number of chunks scanned per tick", 2.f, 1.f, 16.f, 1.f);

    BoolSetting mRenderOverlay = BoolSetting("Render Overlay", "Renders the chunk highlights", true);
    BoolSetting mRenderFill = BoolSetting("Render Fill", "Fills the highlighted chunk", true);
    BoolSetting mRenderBorder = BoolSetting("Render Border", "Draws a border around the highlighted chunk", true);
    NumberSetting mRenderHeight = NumberSetting("Render Height", "Height of the highlight in blocks", 1.f, 1.f, 320.f, 1.f);
    BoolSetting mShowTooltip = BoolSetting("Show Tooltip", "Shows a detailed panel when hovering a highlighted chunk", true);
    NumberSetting mTooltipDelay = NumberSetting("Tooltip Delay", "Milliseconds of hovering before the panel appears", 150.f, 0.f, 2000.f, 10.f);
    NumberSetting mOpacity = NumberSetting("Opacity", "Opacity of the chunk highlight", 0.35f, 0.f, 1.f, 0.01f);
    NumberSetting mChunkWidth = NumberSetting("Chunk Width", "Line width of the chunk border", 1.5f, 0.5f, 6.f, 0.1f);

    ColorSetting mConfidenceLow = ColorSetting("Low Confidence", "Colour of a low confidence chunk", 0.f, 0.85f, 0.35f, 1.f);
    ColorSetting mConfidenceModerate = ColorSetting("Moderate Confidence", "Colour of a moderate confidence chunk", 0.95f, 0.9f, 0.25f, 1.f);
    ColorSetting mConfidenceHigh = ColorSetting("High Confidence", "Colour of a high confidence chunk", 1.f, 0.55f, 0.15f, 1.f);
    ColorSetting mConfidenceVeryHigh = ColorSetting("Very High Confidence", "Colour of a very high confidence chunk", 1.f, 0.25f, 0.25f, 1.f);

    // ---------------- Runtime state ----------------
    std::map<std::pair<int, int>, ChunkData> mChunks;
    mutable std::mutex mChunkMutex;

    // The chunk the mouse is currently hovering over, and when it started.
    std::pair<int, int> mHoveredChunk = { 0, 0 };
    bool mHovering = false;
    std::chrono::steady_clock::time_point mHoverStart = {};

    // Chunks queued for a (re)scan.
    std::vector<std::pair<int, int>> mScanQueue;
    std::vector<std::pair<int, int>> mActiveScans;

    // Chunks that had a block placed or broken in them. They are re-scanned
    // on the next tick so the highlights update while the base is being
    // built instead of only every few seconds.
    std::vector<std::pair<int, int>> mDirtyChunks;

    bool scanChunk(int chunkX, int chunkZ, ChunkData& outData);
    void updateHover(const ImVec2& mousePos);
    void renderChunks();
    void renderTooltip(const ChunkData& data);

    float computeScore(ChunkData& data);
    Confidence confidenceFor(float score) const;
    ImColor colorFor(Confidence confidence) const;
    std::string confidenceName(Confidence confidence) const;
    std::string buildReason(const ChunkData& data) const;
};
