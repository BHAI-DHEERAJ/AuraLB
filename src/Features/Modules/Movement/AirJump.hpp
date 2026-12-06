#pragma once
// AirJump - jump while in the air.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AirJump : public ModuleBase<AirJump>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between jumps", 120.f, 0.f, 1000.f, 10.f);
    BoolSetting mHoldSpace = BoolSetting("Hold Space", "Only jump while space is held", true);

    // Horion's legacy mode keeps reporting on-ground the whole time instead of
    // only on the jump edge
    BoolSetting mLegacy = BoolSetting("Legacy", "Always report on-ground instead of only on the jump", false);

    AirJump() : ModuleBase<AirJump>("AirJump", "Jump even you're not on the ground", ModuleCategory::Movement, 'G', false)
    {
        addSettings(&mDelay, &mHoldSpace, &mLegacy);
        mNames = {{Lowercase, "airjump"},
                  {LowercaseSpaced, "air jump"},
                  {Normal, "AirJump"},
                  {NormalSpaced, "Air Jump"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mHoldSpace.mValue ? "space" : "auto"; }

private:
    uint64_t mLastJump = 0;
};
