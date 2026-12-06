#pragma once
// AutoEat - eats food when your hunger drops.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoEat : public ModuleBase<AutoEat>
{
public:
    NumberSetting mHunger = NumberSetting("Hunger", "Eat below this hunger value", 16.f, 1.f, 19.f, 1.f);
    BoolSetting mOffhand = BoolSetting("Offhand", "Also eat food for the offhand slot", false);

    AutoEat() : ModuleBase<AutoEat>("AutoEat", "Eats food when you are hungry", ModuleCategory::Player, 0, false)
    {
        addSettings(&mHunger, &mOffhand);
        mNames = {{Lowercase, "autoeat"},
                  {LowercaseSpaced, "auto eat"},
                  {Normal, "AutoEat"},
                  {NormalSpaced, "Auto Eat"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "below " + std::to_string(static_cast<int>(mHunger.mValue)); }

private:
    uint64_t mLastEat = 0;
    float mBestFood = -1.f;
};
