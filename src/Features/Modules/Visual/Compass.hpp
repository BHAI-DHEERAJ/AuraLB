#pragma once
// Compass - a small compass strip at the top of the screen.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Compass : public ModuleBase<Compass>
{
public:
    NumberSetting mWidth = NumberSetting("Width", "Width of the compass strip", 220.f, 120.f, 420.f, 10.f);
    NumberSetting mOffsetY = NumberSetting("Y", "Distance from the top of the screen", 24.f, 0.f, 400.f, 4.f);
    BoolSetting mDegrees = BoolSetting("Degrees", "Show the yaw in degrees", true);

    Compass() : ModuleBase<Compass>("Compass", "Shows a compass strip with your heading", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mWidth, &mOffsetY, &mDegrees);
        mNames = {{Lowercase, "compass"},
                  {LowercaseSpaced, "compass"},
                  {Normal, "Compass"},
                  {NormalSpaced, "Compass"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mWidth.mValue)) + "px"; }
};
