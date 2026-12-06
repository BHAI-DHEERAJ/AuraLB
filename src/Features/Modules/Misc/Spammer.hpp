#pragma once
// Spammer - sends a preset message over and over.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Spammer : public ModuleBase<Spammer>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two messages", 3000.f, 500.f, 60000.f, 100.f);
    EnumSettingT<int> mMessage = EnumSettingT<int>("Message", "The message that gets sent", 0, "auralb on top",
                                                   "auralb > horion", "gg", "buying shulkers", "ez");

    Spammer() : ModuleBase<Spammer>("Spammer", "Spams a message in a specified delay", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDelay, &mMessage);
        mNames = {{Lowercase, "spammer"},
                  {LowercaseSpaced, "spammer"},
                  {Normal, "Spammer"},
                  {NormalSpaced, "Spammer"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastMessage = 0;
};
