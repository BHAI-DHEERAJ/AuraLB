#pragma once
// HighJump - makes every jump go higher.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class HighJump : public ModuleBase<HighJump>
{
public:
    NumberSetting mHeight = NumberSetting("Height", "Vertical speed applied when jumping", 0.55f, 0.42f, 1.5f, 0.01f);
    BoolSetting mAutoJump = BoolSetting("Auto Jump", "Jump without holding space", false);

    HighJump() : ModuleBase<HighJump>("HighJump", "Jump higher than normally possible", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mHeight, &mAutoJump);
        mNames = {{Lowercase, "highjump"},
                  {LowercaseSpaced, "high jump"},
                  {Normal, "HighJump"},
                  {NormalSpaced, "High Jump"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mHeight.mValue).substr(0, 4); }
};
