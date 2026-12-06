#pragma once
// Hud - a compact info panel with coordinates, speed and a compass.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Hud : public ModuleBase<Hud>
{
public:
    BoolSetting mCoords = BoolSetting("Coords", "Show your position", true);
    BoolSetting mSpeed = BoolSetting("Speed", "Show your horizontal speed", true);
    BoolSetting mFps = BoolSetting("FPS", "Show the frame rate", true);
    BoolSetting mDirection = BoolSetting("Direction", "Show the compass direction", true);
    BoolSetting mBackground = BoolSetting("Background", "Draw a panel behind the text", true);

    Hud() : ModuleBase<Hud>("Hud", "Shows an info panel on your screen", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mCoords, &mSpeed, &mFps, &mDirection, &mBackground);
        mNames = {{Lowercase, "hud"}, {LowercaseSpaced, "hud"}, {Normal, "Hud"}, {NormalSpaced, "Hud"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return mCoords.mValue ? "coords" : "fps"; }
};
