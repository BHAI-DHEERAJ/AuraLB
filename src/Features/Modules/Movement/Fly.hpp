#pragma once
// Fly - lets you move through the air.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Fly : public ModuleBase<Fly>
{
public:
    enum class Mode
    {
        Velocity,
        Jump,
        Glide
    };

    EnumSettingT<Mode> mMode = EnumSettingT<Mode>("Mode", "How the flight is applied", Mode::Velocity, "Velocity", "Jump",
                                                  "Glide");
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal flight speed", 1.2f, 0.1f, 5.f, 0.05f);
    NumberSetting mVerticalSpeed = NumberSetting("Vertical Speed", "Up/down speed while flying", 1.f, 0.1f, 4.f, 0.05f);
    BoolSetting mTimer = BoolSetting("Timer Boost", "Speeds up the game timer while flying", false);
    NumberSetting mTimerSpeed = NumberSetting("Timer Speed", "Tick rate applied by the timer boost", 40.f, 20.f, 120.f, 1.f);

    Fly() : ModuleBase<Fly>("Fly", "Enables fly like in creative mode", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mMode, &mSpeed, &mVerticalSpeed, &mTimer, &mTimerSpeed);
        VISIBILITY_CONDITION(mTimerSpeed, mTimer.mValue);
        mNames = {{Lowercase, "fly"}, {LowercaseSpaced, "fly"}, {Normal, "Fly"}, {NormalSpaced, "Fly"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onPacketOut(class PacketOutEvent& event);

    std::string getSettingDisplay() override { return mMode.mValues[mMode.as<int>()]; }

private:
    uint64_t mLastJump = 0;
    float mGlideFriction = 1.f;
};
