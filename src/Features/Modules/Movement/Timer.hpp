#pragma once
// Timer - changes the game speed.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Timer : public ModuleBase<Timer>
{
public:
    NumberSetting mSpeed = NumberSetting("Ticks per second", "Ticks per second, 20 is vanilla", 26.f, 5.f, 100.f, 1.f);
    BoolSetting mOnlyWhileMoving = BoolSetting("Only While Moving", "Only speed up while moving", false);

    Timer() : ModuleBase<Timer>("Timer", "Increase the ticks per second", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mSpeed, &mOnlyWhileMoving);
        mNames = {{Lowercase, "timer"},
                  {LowercaseSpaced, "timer"},
                  {Normal, "Timer"},
                  {NormalSpaced, "Timer"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mSpeed.mValue)) + " tps"; }

private:
    static void restore();
};
