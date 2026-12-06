#pragma once
// AutoArmor - equips the best armor you are carrying.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoArmor : public ModuleBase<AutoArmor>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two equips", 120.f, 0.f, 1000.f, 20.f);
    BoolSetting mHotbarOnly = BoolSetting("Hotbar Only", "Only look at the hotbar", false);

    AutoArmor() : ModuleBase<AutoArmor>("AutoArmor", "Wears the best armor in your inventory", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mDelay, &mHotbarOnly);
        mNames = {{Lowercase, "autoarmor"},
                  {LowercaseSpaced, "auto armor"},
                  {Normal, "AutoArmor"},
                  {NormalSpaced, "Auto Armor"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastEquip = 0;
};
