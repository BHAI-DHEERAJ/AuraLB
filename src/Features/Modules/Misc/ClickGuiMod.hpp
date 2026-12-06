#pragma once
// ClickGuiMod - re-opens the menu with a key of its own.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ClickGuiMod : public ModuleBase<ClickGuiMod>
{
public:
    BoolSetting mDarken = BoolSetting("Darken", "Dim the game behind the menu", true);

    ClickGuiMod() : ModuleBase<ClickGuiMod>("ClickGui", "Opens the click gui, Shift does the same", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mDarken);
        mNames = {{Lowercase, "clickgui"},
                  {LowercaseSpaced, "click gui"},
                  {Normal, "ClickGui"},
                  {NormalSpaced, "Click Gui"}};
    }

    void onEnable() override;
    void onDisable() override;

    std::string getSettingDisplay() override { return mDarken.mValue ? "darken" : "plain"; }
};
