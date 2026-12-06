#pragma once
// AutoClicker - clicks for you at a randomized cps.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoClicker : public ModuleBase<AutoClicker>
{
public:
    enum class Button
    {
        Left,
        Right,
        Both
    };

    EnumSettingT<Button> mButton = EnumSettingT<Button>("Button", "Which button is clicked", Button::Left, "Left", "Right",
                                                       "Both");
    NumberSetting mCPSMin = NumberSetting("CPS Min", "Minimum clicks per second", 9.f, 1.f, 20.f, 1.f);
    NumberSetting mCPSMax = NumberSetting("CPS Max", "Maximum clicks per second", 14.f, 1.f, 20.f, 1.f);
    BoolSetting mHold = BoolSetting("Hold", "Only click while the button is held down", true);
    BoolSetting mWeaponsOnly = BoolSetting("Weapons Only", "Only click while holding a sword", false);

    AutoClicker() : ModuleBase<AutoClicker>("AutoClicker", "A simple autoclicker, automatically clicks for you", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mButton, &mCPSMin, &mCPSMax, &mHold, &mWeaponsOnly);
        mNames = {{Lowercase, "autoclicker"},
                  {LowercaseSpaced, "auto clicker"},
                  {Normal, "AutoClicker"},
                  {NormalSpaced, "Auto Clicker"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override
    {
        return std::to_string(static_cast<int>(mCPSMin.mValue)) + "-" + std::to_string(static_cast<int>(mCPSMax.mValue)) + " cps";
    }

private:
    void click(bool left, bool right);
    float mNextCps = 10.f;
    uint64_t mLastClick = 0;
    uint64_t mLastTime = 0;
};
