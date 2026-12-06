#pragma once
// Radar - Horion's rectangular radar with its grid.
//
// Horion's Radar.cpp registers "Show Grid", "Size", "Pixel Size", "Zoom",
// "Background Opacity" and "Pixel Opacity". The radar itself is a square of
// dots, not a circle, and the grid is what makes it readable.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Radar : public ModuleBase<Radar>
{
public:
    BoolSetting mShowGrid = BoolSetting("Show Grid", "Draw the position grid", true);
    NumberSetting mSize = NumberSetting("Size", "Radius of the radar in pixels", 70.f, 40.f, 160.f, 2.f);
    NumberSetting mPixelSize = NumberSetting("Pixel Size", "Size of a player dot", 3.f, 1.f, 6.f, 0.5f);
    NumberSetting mZoom = NumberSetting("Zoom", "How much of the world is shown", 48.f, 8.f, 128.f, 4.f);
    NumberSetting mBackgroundOpacity = NumberSetting("Background Opacity", "Background alpha", 0.66f, 0.f, 1.f, 0.02f);
    NumberSetting mPixelOpacity = NumberSetting("Pixel Opacity", "Dot alpha", 1.f, 0.2f, 1.f, 0.02f);

    // kept from the older radar so existing configs keep working
    NumberSetting mPosX = NumberSetting("X", "Horizontal position on screen", 0.82f, 0.f, 1.f, 0.01f);
    NumberSetting mPosY = NumberSetting("Y", "Vertical position on screen", 0.78f, 0.f, 1.f, 0.01f);
    BoolSetting mMobs = BoolSetting("Mobs", "Also show mobs", false);

    Radar() : ModuleBase<Radar>("Radar", "Radar", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mShowGrid, &mSize, &mPixelSize, &mZoom, &mBackgroundOpacity, &mPixelOpacity, &mPosX, &mPosY,
                    &mMobs);
        mNames = {{Lowercase, "radar"}, {LowercaseSpaced, "radar"}, {Normal, "Radar"}, {NormalSpaced, "Radar"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mZoom.mValue)) + "m"; }
};
