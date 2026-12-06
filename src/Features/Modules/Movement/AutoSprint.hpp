#pragma once
// AutoSprint - always sprints, Horion's "all directions" option included.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoSprint : public ModuleBase<AutoSprint>
{
public:
    BoolSetting mAllDirections = BoolSetting("All Directions", "Sprint even when not moving forward", false);

    AutoSprint() : ModuleBase<AutoSprint>("AutoSprint", "Automatically sprint without holding the key",
                                          ModuleCategory::Movement, 0, false)
    {
        addSettings(&mAllDirections);
        mNames = {{Lowercase, "autosprint"},
                  {LowercaseSpaced, "auto sprint"},
                  {Normal, "AutoSprint"},
                  {NormalSpaced, "Auto Sprint"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
};
