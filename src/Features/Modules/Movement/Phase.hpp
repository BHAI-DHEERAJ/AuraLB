#pragma once
// Phase - walk through blocks.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Phase : public ModuleBase<Phase>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed while phasing", 0.3f, 0.05f, 1.f, 0.01f);
    BoolSetting mVertical = BoolSetting("Vertical", "Also phase up and down with jump and sneak", false);

    Phase() : ModuleBase<Phase>("Phase", "Lets you walk through solid blocks", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mVertical);
        mNames = {{Lowercase, "phase"},
                  {LowercaseSpaced, "phase"},
                  {Normal, "Phase"},
                  {NormalSpaced, "Phase"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }
};
