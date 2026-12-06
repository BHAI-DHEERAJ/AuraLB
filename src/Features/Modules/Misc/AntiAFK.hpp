#pragma once
// AntiAFK - keeps you from being kicked for standing still.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AntiAFK : public ModuleBase<AntiAFK>
{
public:
    NumberSetting mInterval = NumberSetting("Interval", "Milliseconds between two actions", 15000.f, 1000.f, 120000.f, 500.f);
    BoolSetting mJump = BoolSetting("Jump", "Jump instead of sneaking", true);
    BoolSetting mRotate = BoolSetting("Rotate", "Also swing the view around", false);

    AntiAFK() : ModuleBase<AntiAFK>("AntiAFK", "Keeps you from being kicked for being idle", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mInterval, &mJump, &mRotate);
        mNames = {{Lowercase, "antiafk"},
                  {LowercaseSpaced, "anti afk"},
                  {Normal, "AntiAFK"},
                  {NormalSpaced, "Anti AFK"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mInterval.mValue / 1000)) + "s"; }

private:
    uint64_t mLastAction = 0;
};
