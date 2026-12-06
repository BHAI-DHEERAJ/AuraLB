#pragma once
// Spammer - sends a preset message over and over.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Spammer : public ModuleBase<Spammer>
{
public:
    // Horion: delay (1-10 seconds), length (1-60 random characters), bypass
    NumberSetting mDelay = NumberSetting("Delay", "Seconds between two messages", 3.f, 1.f, 10.f, 1.f);
    NumberSetting mLength = NumberSetting("Length", "Characters of random text appended when bypassing", 8.f, 1.f, 60.f,
                                          1.f);
    BoolSetting mBypass = BoolSetting("Bypass", "Append random text so the message is not filtered", false);
    EnumSettingT<int> mMessage = EnumSettingT<int>("Message", "The message that gets sent", 0, "auralb on top",
                                                   "auralb > horion", "gg", "buying shulkers", "ez");

    Spammer() : ModuleBase<Spammer>("Spammer", "Spams a message in a specified delay", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDelay, &mLength, &mBypass, &mMessage);
        mNames = {{Lowercase, "spammer"},
                  {LowercaseSpaced, "spammer"},
                  {Normal, "Spammer"},
                  {NormalSpaced, "Spammer"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "s"; }

private:
    uint64_t mLastMessage = 0;
};
