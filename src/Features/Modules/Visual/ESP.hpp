#pragma once
// ESP - boxes, health bars and nametags around actors.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ESP : public ModuleBase<ESP>
{
public:
    BoolSetting mBox = BoolSetting("Box", "Draw a box around every actor", true);
    BoolSetting mHealth = BoolSetting("Health", "Show a health bar next to the box", true);
    BoolSetting mNametags = BoolSetting("Nametags", "Show the actor name above the box", true);
    BoolSetting mDistance = BoolSetting("Distance", "Show the distance in the nametag", true);
    BoolSetting mMobs = BoolSetting("Mobs", "Also draw boxes around mobs", false);
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to draw", 64.f, 8.f, 9999.f, 4.f);
    // Horion's own ESP switches: rainbow colouring, mob esp and a flat 2d box
    BoolSetting mRainbow = BoolSetting("Rainbow", "Cycle the box colour", false);
    BoolSetting mMobEsp = BoolSetting("MobEsp", "Draw a box around mobs as well", false);
    BoolSetting m2d = BoolSetting("2d", "Draw a flat 2d box instead of the full 3d one", false);
    BoolSetting mDebug = BoolSetting("Debug", "Print the camera state to the console once a second", false);

    ESP() : ModuleBase<ESP>("ESP", "Makes it easier to find entities around you", ModuleCategory::Visual, 'O', false)
    {
        addSettings(&mBox, &mHealth, &mNametags, &mDistance, &mMobs, &mRange, &mRainbow, &mMobEsp, &m2d);
        mNames = {{Lowercase, "esp"}, {LowercaseSpaced, "esp"}, {Normal, "ESP"}, {NormalSpaced, "ESP"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + " blocks"; }
};
