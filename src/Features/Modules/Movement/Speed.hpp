#pragma once
// Speed - increases your movement speed.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Speed : public ModuleBase<Speed>
{
public:
    enum class Mode
    {
        Friction,
        Strafe,
        Timer
    };

    EnumSettingT<Mode> mMode =
        EnumSettingT<Mode>("Mode", "How the speed is applied", Mode::Friction, "Friction", "Strafe", "Timer");
    NumberSetting mSpeed = NumberSetting("Speed", "The speed to move at", 0.62f, 0.1f, 3.f, 0.01f);
    NumberSetting mFriction = NumberSetting("Friction", "Friction multiplier, higher keeps speed longer", 0.975f, 0.5f, 1.f,
                                            0.005f);
    BoolSetting mOnlyOnGround = BoolSetting("Only On Ground", "Only apply speed while on the ground", false);
    BoolSetting mTimer = BoolSetting("Timer Boost", "Apply a tick rate boost", false);
    NumberSetting mTimerSpeed = NumberSetting("Timer Speed", "The tick rate used on the timer boost", 30.f, 20.f, 100.f, 1.f);

    Speed() : ModuleBase<Speed>("Speed", "Speed up!", ModuleCategory::Movement, VK_NUMPAD2, false)
    {
        addSettings(&mMode, &mSpeed, &mFriction, &mOnlyOnGround, &mTimer, &mTimerSpeed);
        VISIBILITY_CONDITION(mFriction, mMode.mValue == Mode::Friction);
        VISIBILITY_CONDITION(mTimerSpeed, mTimer.mValue);
        mNames = {{Lowercase, "speed"}, {LowercaseSpaced, "speed"}, {Normal, "Speed"}, {NormalSpaced, "Speed"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mMode.mValues[mMode.as<int>()]; }

private:
    float mCurrentFriction = 1.f;
};
