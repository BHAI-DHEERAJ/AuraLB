#pragma once
// Aimbot - Horion's aimbot, with its exact switches and its turn-delta maths.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Actor;

class Aimbot : public ModuleBase<Aimbot>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Aim range", 5.f, 3.f, 8.f, 0.1f);
    BoolSetting mRequireClick = BoolSetting("Require click", "Only aim while the attack button is down", false);
    BoolSetting mSwordsOnly = BoolSetting("Only swords/axes", "Only aim while holding a sword or an axe", false);
    BoolSetting mVertical = BoolSetting("Vertical", "Also aim up and down", true);
    NumberSetting mHorizontalSpeed = NumberSetting("Horizontal Speed", "How fast the view turns", 45.f, 10.f, 90.f, 1.f);
    NumberSetting mVerticalSpeed = NumberSetting("Vertical Speed", "How fast the view pitches", 45.f, 10.f, 90.f, 1.f);
    NumberSetting mHorizontalRange = NumberSetting("Horizontal Range", "Only aim at targets inside this yaw angle", 90.f,
                                                  20.f, 180.f, 1.f);
    NumberSetting mVerticalRange = NumberSetting("Vertical Range", "Only aim at targets inside this pitch angle", 90.f,
                                                20.f, 180.f, 1.f);
    BoolSetting mAimLock = BoolSetting("Aim Lock", "Snap straight onto the target", false);

    Aimbot() : ModuleBase<Aimbot>("Aimbot", "Automatically aims at the nearest entity", ModuleCategory::Combat, 0,
                                  false)
    {
        addSettings(&mRange, &mRequireClick, &mSwordsOnly, &mVertical, &mHorizontalSpeed, &mVerticalSpeed,
                    &mHorizontalRange, &mVerticalRange, &mAimLock);
        mNames = {{Lowercase, "aimbot"},
                  {LowercaseSpaced, "aim bot"},
                  {Normal, "Aimbot"},
                  {NormalSpaced, "Aim Bot"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    Actor* mTarget = nullptr;
};
