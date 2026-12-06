#pragma once
// Nametags - replaces the vanilla nametags with a cleaner overlay.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <Features/Events/NametagRenderEvent.hpp>

class Nametags : public ModuleBase<Nametags>
{
public:
    BoolSetting mHealth = BoolSetting("Health", "Show the health of the actor", true);
    BoolSetting mDistance = BoolSetting("Distance", "Show the distance to the actor", true);
    BoolSetting mHideVanilla = BoolSetting("Hide Vanilla", "Cancel the game nametags while this is on", false);
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to draw", 48.f, 8.f, 128.f, 4.f);

    // Horion's own switches
    BoolSetting mUnderline = BoolSetting("Underline", "Underline the name", true);
    BoolSetting mArmor = BoolSetting("Armor", "Show the armour the player is wearing", true);
    NumberSetting mOpacity = NumberSetting("Opacity", "Background opacity", 0.58f, 0.f, 1.f, 0.02f);

    Nametags() : ModuleBase<Nametags>("Nametags", "Shows betterar aways", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mHealth, &mDistance, &mHideVanilla, &mRange, &mUnderline, &mArmor, &mOpacity);
        mNames = {{Lowercase, "nametags"},
                  {LowercaseSpaced, "name tags"},
                  {Normal, "Nametags"},
                  {NormalSpaced, "Name Tags"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);
    void onNametagRender(class NametagRenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + " blocks"; }
};
