#pragma once
// Sprint - always sprints.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Sprint : public ModuleBase<Sprint>
{
public:
    BoolSetting mOnlyMoving = BoolSetting("Only Moving", "Only sprint while move keys are held", true);

    Sprint() : ModuleBase<Sprint>("Sprint", "Automatically sprints", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mOnlyMoving);
        mNames = {{Lowercase, "sprint"}, {LowercaseSpaced, "sprint"}, {Normal, "Sprint"}, {NormalSpaced, "Sprint"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mOnlyMoving.mValue ? "moving" : "always"; }
};
