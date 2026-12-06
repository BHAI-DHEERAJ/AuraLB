#pragma once
// MidClick - middle click a player to add or remove them from the friend list.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class MidClick : public ModuleBase<MidClick>
{
public:
    MidClick() : ModuleBase<MidClick>("MidClick", "Click a player with your mouse wheel to add as friend",
                                      ModuleCategory::Player, 0, false)
    {
        mNames = {{Lowercase, "midclick"},
                  {LowercaseSpaced, "mid click"},
                  {Normal, "MidClick"},
                  {NormalSpaced, "Mid Click"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    bool mWasDown = false;
};
