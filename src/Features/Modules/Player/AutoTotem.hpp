#pragma once
// AutoTotem - keeps a totem of undying in your offhand.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoTotem : public ModuleBase<AutoTotem>
{
public:
    NumberSetting mHealth = NumberSetting("Health", "Only hold a totem below this health", 20.f, 1.f, 20.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between checks", 150.f, 0.f, 1000.f, 10.f);
    BoolSetting mAlways = BoolSetting("Always", "Ignore the health setting", true);

    AutoTotem() : ModuleBase<AutoTotem>("AutoTotem", "Automatically puts totems into your offhand", ModuleCategory::Player, 0, false)
    {
        addSettings(&mHealth, &mDelay, &mAlways);
        mNames = {{Lowercase, "autototem"},
                  {LowercaseSpaced, "auto totem"},
                  {Normal, "AutoTotem"},
                  {NormalSpaced, "Auto Totem"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mAlways.mValue ? "always" : "below " + std::to_string(static_cast<int>(mHealth.mValue)); }

private:
    uint64_t mLastSwap = 0;
};
