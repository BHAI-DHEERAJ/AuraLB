#pragma once
// AutoGapple - eats a golden apple when your health drops.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoGapple : public ModuleBase<AutoGapple>
{
public:
    NumberSetting mHealth = NumberSetting("Health", "Eat when health drops below this", 14.f, 1.f, 20.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two apples", 1200.f, 200.f, 4000.f, 100.f);

    AutoGapple() : ModuleBase<AutoGapple>("AutoGapple", "Auto eat gapples if you're low health", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mHealth, &mDelay);
        mNames = {{Lowercase, "autogapple"},
                  {LowercaseSpaced, "auto gapple"},
                  {Normal, "AutoGapple"},
                  {NormalSpaced, "Auto Gapple"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "below " + std::to_string(static_cast<int>(mHealth.mValue)); }

private:
    uint64_t mLastEat = 0;
};
