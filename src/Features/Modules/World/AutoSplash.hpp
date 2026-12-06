#pragma once
// AutoSplash - throws a splash potion when you are low.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoSplash : public ModuleBase<AutoSplash>
{
public:
    NumberSetting mHealth = NumberSetting("Health", "Throw below this health", 12.f, 1.f, 20.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two throws", 1500.f, 200.f, 6000.f, 100.f);
    BoolSetting mOnlySplash = BoolSetting("Only Splash", "Only use items named splash", true);

    AutoSplash() : ModuleBase<AutoSplash>("AutoSplash", "Throws a splash potion while you are hurt", ModuleCategory::World, 0, false)
    {
        addSettings(&mHealth, &mDelay, &mOnlySplash);
        mNames = {{Lowercase, "autosplash"},
                  {LowercaseSpaced, "auto splash"},
                  {Normal, "AutoSplash"},
                  {NormalSpaced, "Auto Splash"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "below " + std::to_string(static_cast<int>(mHealth.mValue)); }

private:
    uint64_t mLastThrow = 0;
};
