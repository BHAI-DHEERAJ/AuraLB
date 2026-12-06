#pragma once
// Jetpack - hold jump to fly, Horion's movement module of the same name.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Jetpack : public ModuleBase<Jetpack>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed", 1.f, 0.2f, 3.f, 0.1f);
    NumberSetting mThrust = NumberSetting("Thrust", "Upward speed while jumping", 0.5f, 0.1f, 2.f, 0.05f);
    BoolSetting mBypass = BoolSetting("Bypass", "Slow the ascent down to look like a jump", true);

    Jetpack() : ModuleBase<Jetpack>("Jetpack", "Fly around like you had a Jetpack!", ModuleCategory::Movement, 'F',
                                    false)
    {
        addSettings(&mSpeed, &mThrust, &mBypass);
        mNames = {{Lowercase, "jetpack"},
                  {LowercaseSpaced, "jet pack"},
                  {Normal, "Jetpack"},
                  {NormalSpaced, "Jet Pack"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
};
