#pragma once
// Jesus - walk on water.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Jesus : public ModuleBase<Jesus>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed while walking on water", 0.35f, 0.05f, 1.f, 0.01f);
    BoolSetting mOnlyStill = BoolSetting("Only While Still", "Only float when you are not moving", false);

    Jesus() : ModuleBase<Jesus>("Jesus", "Walk on the surface of water", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mOnlyStill);
        mNames = {{Lowercase, "jesus"},
                  {LowercaseSpaced, "jesus"},
                  {Normal, "Jesus"},
                  {NormalSpaced, "Jesus"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }
};
