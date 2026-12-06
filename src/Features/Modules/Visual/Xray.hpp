#pragma once
// Xray - only renders the ores around you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <string>
#include <vector>

class Xray : public ModuleBase<Xray>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to highlight ores", 32.f, 8.f, 96.f, 4.f);
    BoolSetting mOres = BoolSetting("Ores", "Highlight ores", true);
    BoolSetting mDebris = BoolSetting("Debris", "Highlight ancient debris", true);
    BoolSetting mContainers = BoolSetting("Containers", "Highlight chests and barrels", false);
    BoolSetting mTracers = BoolSetting("Tracers", "Draw a line to every highlighted block", false);

    Xray() : ModuleBase<Xray>("Xray", "Highlights ores through the world", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mRange, &mOres, &mDebris, &mContainers, &mTracers);
        mNames = {{Lowercase, "xray"}, {LowercaseSpaced, "x ray"}, {Normal, "Xray"}, {NormalSpaced, "X Ray"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + "m"; }

private:
    struct OreBlock
    {
        glm::ivec3 mPos;
        ImU32 mColor;
    };

    void scan();
    std::vector<OreBlock> mBlocks;
    uint64_t mLastScan = 0;
};
