#pragma once
// FastEat - removes the eating cooldown.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FastEat : public ModuleBase<FastEat>
{
public:
    NumberSetting mMultiplier = NumberSetting("Multiplier", "How much faster eating is", 2.f, 1.f, 6.f, 0.5f);

    FastEat() : ModuleBase<FastEat>("FastEat", "Eats food faster", ModuleCategory::Player, 0, false)
    {
        addSettings(&mMultiplier);
        mNames = {{Lowercase, "fasteat"},
                  {LowercaseSpaced, "fast eat"},
                  {Normal, "FastEat"},
                  {NormalSpaced, "Fast Eat"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mMultiplier.mValue).substr(0, 3) + "x"; }

private:
    static void applySlowdown(class Actor* player, float value);
};
