#pragma once
// TriggerBot - attacks whatever entity is under the crosshair.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Actor;

class TriggerBot : public ModuleBase<TriggerBot>
{
public:
    NumberSetting mAPS = NumberSetting("APS", "Attacks per second", 12.f, 1.f, 20.f, 0.5f);
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to attack from", 6.f, 2.f, 12.f, 0.1f);
    BoolSetting mWeaponsOnly = BoolSetting("Weapons Only", "Only attack while holding a sword", false);
    BoolSetting mSwing = BoolSetting("Swing", "Play the swing animation", true);

    TriggerBot() : ModuleBase<TriggerBot>("TriggerBot", "Attacks the entity under your crosshair", ModuleCategory::Combat, 0,
                                          false)
    {
        addSettings(&mAPS, &mRange, &mWeaponsOnly, &mSwing);
        mNames = {{Lowercase, "triggerbot"},
                  {LowercaseSpaced, "trigger bot"},
                  {Normal, "TriggerBot"},
                  {NormalSpaced, "Trigger Bot"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mAPS.mValue)) + " aps"; }

private:
    uint64_t mLastAttack = 0;
};
