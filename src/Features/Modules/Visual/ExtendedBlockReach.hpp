#pragma once
// ExtendedBlockReach - a visual outline of how far you can interact.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ExtendedBlockReach : public ModuleBase<ExtendedBlockReach>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Radius that is drawn", 6.f, 2.f, 16.f, 0.5f);
    BoolSetting mCircle = BoolSetting("Circle", "Draw a circle instead of a square", true);

    ExtendedBlockReach() : ModuleBase<ExtendedBlockReach>("ExtendedBlockReach", "Extended reach for placing/breaking blocks", ModuleCategory::Player, 0, false)
    {
        addSettings(&mRange, &mCircle);
        mNames = {{Lowercase, "extendedblockreach"},
                  {LowercaseSpaced, "extended block reach"},
                  {Normal, "ExtendedBlockReach"},
                  {NormalSpaced, "Extended Block Reach"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue * 2)) + "m wide"; }
};
