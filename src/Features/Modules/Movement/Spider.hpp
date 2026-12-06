#pragma once
// Spider - climbs up walls by re-jumping while touching them.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Spider : public ModuleBase<Spider>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Upwards speed while climbing", 0.28f, 0.1f, 0.6f, 0.01f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between climb steps", 80.f, 0.f, 500.f, 10.f);

    Spider() : ModuleBase<Spider>("Spider", "Climb walls like a spider", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mDelay);
        mNames = {{Lowercase, "spider"},
                  {LowercaseSpaced, "spider"},
                  {Normal, "Spider"},
                  {NormalSpaced, "Spider"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }

private:
    uint64_t mLastClimb = 0;
};
