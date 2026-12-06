#pragma once
// Bhop - bunny hops, jumping again the moment you touch the ground.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Bhop : public ModuleBase<Bhop>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed while hopping", 0.42f, 0.1f, 1.2f, 0.01f);
    NumberSetting mJumpDelay = NumberSetting("Jump Delay", "Milliseconds between jumps", 60.f, 0.f, 500.f, 10.f);
    BoolSetting mOnlyMoving = BoolSetting("Only While Moving", "Only hop while a movement key is held", true);
    BoolSetting mAutoJump = BoolSetting("Auto Jump", "Jump even when space is not held", true);

    Bhop() : ModuleBase<Bhop>("Bhop", "Automatically bunny hops for you", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mJumpDelay, &mOnlyMoving, &mAutoJump);
        mNames = {{Lowercase, "bhop"}, {LowercaseSpaced, "bunny hop"}, {Normal, "Bhop"}, {NormalSpaced, "Bunny Hop"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4) + " speed"; }

private:
    uint64_t mLastJump = 0;
};
