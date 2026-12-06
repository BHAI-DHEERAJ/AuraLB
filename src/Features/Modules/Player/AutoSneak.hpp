#pragma once
// AutoSneak - keeps you sneaking.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoSneak : public ModuleBase<AutoSneak>
{
public:
    BoolSetting mOnlyWhileStill = BoolSetting("Only While Still", "Only sneak when you are not moving", false);
    BoolSetting mWhileUsing = BoolSetting("While Using", "Sneak while right clicking an item", false);

    AutoSneak() : ModuleBase<AutoSneak>("AutoSneak", "Automatically sneak without holding the key", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mOnlyWhileStill, &mWhileUsing);
        mNames = {{Lowercase, "autosneak"},
                  {LowercaseSpaced, "auto sneak"},
                  {Normal, "AutoSneak"},
                  {NormalSpaced, "Auto Sneak"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mOnlyWhileStill.mValue ? "still" : "always"; }
};
