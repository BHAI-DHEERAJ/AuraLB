#pragma once
// RespawnAnchorESP - finds respawn anchors (and optionally beds) around you and
// draws them either as boxes, tracers, or both.
//
// The scan is chunk-limited instead of a full cube, so a 9999 block range stays
// cheap: every loaded chunk in range is walked once per second and only the
// anchor blocks inside it are kept.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <string>
#include <vector>

#include <Utils/Structs.hpp>

class RespawnAnchorESP : public ModuleBase<RespawnAnchorESP>
{
public:
    enum class RenderMode
    {
        Box,
        Tracer,
        Both,
    };

    NumberSetting mRange = NumberSetting("Range", "How far to look for anchors", 9999.f, 16.f, 9999.f, 16.f);
    EnumSettingT<RenderMode> mMode = EnumSettingT<RenderMode>("Mode", "How anchors are drawn", RenderMode::Both, "Box",
                                                             "Tracer", "Both");
    BoolSetting mBeds = BoolSetting("Beds", "Also show beds", false);
    BoolSetting mFill = BoolSetting("Fill", "Fill the boxes instead of only outlining them", false);
    BoolSetting mShowDistance = BoolSetting("Distance", "Print the distance next to every anchor", true);
    NumberSetting mMaxResults = NumberSetting("Max Results", "Upper bound of anchors to draw", 400.f, 16.f, 9999.f, 16.f);

    RespawnAnchorESP() : ModuleBase<RespawnAnchorESP>("RespawnAnchorESP", "Draws respawn anchors around you",
                                                      ModuleCategory::Visual, 0, false)
    {
        addSettings(&mRange, &mMode, &mBeds, &mFill, &mShowDistance, &mMaxResults);
        mNames = {{Lowercase, "respawnanchoresp"},
                  {LowercaseSpaced, "respawn anchor esp"},
                  {Normal, "RespawnAnchorESP"},
                  {NormalSpaced, "Respawn Anchor ESP"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override
    {
        return std::to_string(static_cast<int>(mRange.mValue)) + "m / " + mMode.mValues[mMode.as<int>()];
    }

private:
    struct Anchor
    {
        glm::ivec3 mPos;
        std::string mName;
        float mDistance;
    };

    // Scans one chunk column, returns how many anchors it added.
    void scanChunk(int chunkX, int chunkZ);
    void scan();

    std::vector<Anchor> mAnchors;
    uint64_t mLastScan = 0;
    int mChunkCursor = 0;
};
