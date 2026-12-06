#pragma once
// FastLadder - climb ladders faster.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FastLadder : public ModuleBase<FastLadder>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Upwards speed on a ladder", 0.35f, 0.1f, 1.f, 0.01f);

    FastLadder() : ModuleBase<FastLadder>("FastLadder", "Climb up ladders faster", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed);
        mNames = {{Lowercase, "fastladder"},
                  {LowercaseSpaced, "fast ladder"},
                  {Normal, "FastLadder"},
                  {NormalSpaced, "Fast Ladder"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }
};
