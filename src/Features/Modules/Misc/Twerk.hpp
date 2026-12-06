#pragma once
// Twerk - spams the sneak key.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Twerk : public ModuleBase<Twerk>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Seconds between two sneaks", 0.15f, 0.05f, 10.f, 0.05f);

    Twerk() : ModuleBase<Twerk>("Twerk", "Crouch Spam", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mDelay);
        mNames = {{Lowercase, "twerk"},
                  {LowercaseSpaced, "twerk"},
                  {Normal, "Twerk"},
                  {NormalSpaced, "Twerk"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mDelay.mValue).substr(0, 4) + "s"; }

private:
    uint64_t mLastToggle = 0;
    bool mSneaking = false;
};
