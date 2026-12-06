#pragma once
// Aimbot - smoothly rotates your view towards the closest target.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Actor;

class Aimbot : public ModuleBase<Aimbot>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to aim at a target", 6.f, 2.f, 9999.f, 0.5f);
    NumberSetting mSpeed = NumberSetting("Speed", "Degrees the view is allowed to move per tick", 35.f, 5.f, 180.f, 5.f);
    NumberSetting mFov = NumberSetting("FOV", "Only aim at targets inside this field of view", 140.f, 30.f, 180.f, 5.f);
    BoolSetting mPlayersOnly = BoolSetting("Players Only", "Only aim at players", true);
    BoolSetting mHoldAttack = BoolSetting("Only While Attacking", "Only aim while the attack button is held", true);

    Aimbot() : ModuleBase<Aimbot>("Aimbot", "Rotates your view towards the closest target", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mRange, &mSpeed, &mFov, &mPlayersOnly, &mHoldAttack);
        mNames = {{Lowercase, "aimbot"},
                  {LowercaseSpaced, "aim bot"},
                  {Normal, "Aimbot"},
                  {NormalSpaced, "Aim Bot"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mSpeed.mValue)) + " dps"; }

private:
    Actor* findTarget(Actor* localPlayer);
    static float wrapAngle(float angle);
};
