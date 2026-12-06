#pragma once
// InstantPlace - places blocks under you the moment you jump.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class InstantPlace : public ModuleBase<InstantPlace>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two places", 50.f, 0.f, 400.f, 5.f);
    BoolSetting mWhileJumping = BoolSetting("While Jumping", "Place whenever you are in the air", true);

    InstantPlace() : ModuleBase<InstantPlace>("InstantPlace", "Keeps a block under you while jumping", ModuleCategory::World, 0, false)
    {
        addSettings(&mDelay, &mWhileJumping);
        mNames = {{Lowercase, "instantplace"},
                  {LowercaseSpaced, "instant place"},
                  {Normal, "InstantPlace"},
                  {NormalSpaced, "Instant Place"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastPlace = 0;
};
