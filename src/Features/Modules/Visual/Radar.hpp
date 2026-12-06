#pragma once
// Radar - a circular radar that shows nearby actors around you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Radar : public ModuleBase<Radar>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Maximum distance shown on the radar", 48.f, 8.f, 128.f, 4.f);
    NumberSetting mSize = NumberSetting("Size", "Radius of the radar in pixels", 70.f, 40.f, 160.f, 2.f);
    NumberSetting mPosX = NumberSetting("X", "Horizontal position on screen", 0.82f, 0.f, 1.f, 0.01f);
    NumberSetting mPosY = NumberSetting("Y", "Vertical position on screen", 0.78f, 0.f, 1.f, 0.01f);
    BoolSetting mMobs = BoolSetting("Mobs", "Also show mobs", false);
    BoolSetting mPlayers = BoolSetting("Players", "Show players", true);

    Radar() : ModuleBase<Radar>("Radar", "Shows nearby actors on a circular radar", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mRange, &mSize, &mPosX, &mPosY, &mMobs, &mPlayers);
        mNames = {{Lowercase, "radar"}, {LowercaseSpaced, "radar"}, {Normal, "Radar"}, {NormalSpaced, "Radar"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + "m"; }
};
