#pragma once
// Derp - spins your head around.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Derp : public ModuleBase<Derp>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Degrees per tick", 25.f, 1.f, 120.f, 1.f);
    BoolSetting mPitch = BoolSetting("Pitch", "Also spin the pitch", true);

    Derp() : ModuleBase<Derp>("Derp", "Makes you look around randomly", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mSpeed, &mPitch);
        mNames = {{Lowercase, "derp"},
                  {LowercaseSpaced, "derp"},
                  {Normal, "Derp"},
                  {NormalSpaced, "Derp"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mSpeed.mValue)) + " dps"; }
};
