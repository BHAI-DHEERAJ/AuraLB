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

    // Horion's own Compass switches
    NumberSetting mOpacity = NumberSetting("Opacity", "Compass strip opacity", 0.8f, 0.1f, 1.f, 0.02f);
    NumberSetting mRange = NumberSetting("Range", "Degrees shown across the strip", 90.f, 45.f, 180.f, 5.f);
    BoolSetting mShowWaypoints = BoolSetting("Show Waypoints", "Also show your waypoints on the strip", true);

    Compass() : ModuleBase<Compass>("Compass", "Compass", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mWidth, &mOffsetY, &mDegrees, &mOpacity, &mRange, &mShowWaypoints);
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
