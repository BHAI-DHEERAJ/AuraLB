#pragma once
// TimeChanger - overrides the client side time of day.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class TimeChanger : public ModuleBase<TimeChanger>
{
public:
    NumberSetting mTime = NumberSetting("Time", "Client side time, 0 is noon, 6 is midnight", 0.f, 0.f, 24.f, 0.5f);
    BoolSetting mFreeze = BoolSetting("Freeze", "Keep the time frozen", true);

    TimeChanger() : ModuleBase<TimeChanger>("TimeChanger", "Changes the client-sided time", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mTime, &mFreeze);
        mNames = {{Lowercase, "timechanger"},
                  {LowercaseSpaced, "time changer"},
                  {Normal, "TimeChanger"},
                  {NormalSpaced, "Time Changer"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mTime.mValue)) + ":00"; }
};
