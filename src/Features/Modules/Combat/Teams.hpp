#pragma once
// Teams - do not attack teammates, Horion's combat filter.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Teams : public ModuleBase<Teams>
{
public:
    BoolSetting mAlliedCheck = BoolSetting("Is Allied", "Ignore players wearing your team's gear", true);
    BoolSetting mColorCheck = BoolSetting("Same Color", "Ignore players whose name colour matches yours", true);

    Teams() : ModuleBase<Teams>("Teams", "Don't attack team members!", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mAlliedCheck, &mColorCheck);
        mNames = {{Lowercase, "teams"}, {LowercaseSpaced, "teams"}, {Normal, "Teams"}, {NormalSpaced, "Teams"}};
    }

    void onEnable() override;
    void onDisable() override;

    // True when this actor should be left alone because it looks like a teammate.
    static bool isTeammate(class Actor* actor, class Actor* self);
};
