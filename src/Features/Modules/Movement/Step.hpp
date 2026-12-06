#pragma once
// Step - lets you walk up full blocks without jumping.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Step : public ModuleBase<Step>
{
public:
    NumberSetting mHeight = NumberSetting("Height", "The step height", 1.5f, 0.6f, 4.f, 0.1f);
    BoolSetting mOnlyOnGround = BoolSetting("Only On Ground", "Only apply the step height while grounded", true);

    Step() : ModuleBase<Step>("Step", "Increases your step height", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mHeight, &mOnlyOnGround);
        mNames = {{Lowercase, "step"}, {LowercaseSpaced, "step"}, {Normal, "Step"}, {NormalSpaced, "Step"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mHeight.mValue).substr(0, 4) + " blocks"; }
};
