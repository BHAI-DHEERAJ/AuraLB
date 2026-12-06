#include "ClickGuiMod.hpp"

#include <Features/GUI/ClickGui.hpp>

// The module is a shortcut to the same window Shift opens, so enabling it just
// opens the gui and disables itself again.
void ClickGuiMod::onEnable()
{
    ClickGui::setOpen(true);
    mWantedState = false;
}

void ClickGuiMod::onDisable() {}
