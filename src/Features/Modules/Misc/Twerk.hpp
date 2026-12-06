#pragma once
// Twerk - spams the sneak key.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Twerk : public ModuleBase<Twerk>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two sneaks", 120.f, 20.f, 1000.f, 10.f);

    Twerk() : ModuleBase<Twerk>("Twerk", "Spams the sneak key", ModuleCategory::Misc, 0, false)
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

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastToggle = 0;
    bool mSneaking = false;
};
