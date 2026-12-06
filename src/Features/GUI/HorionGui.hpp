#pragma once
//
// HorionGui.hpp - a line for line port of Horion's click gui.
//
// Horion's menu is not one window: it draws one floating panel per category, all
// of them open at once, laid out across the top of the screen. Each panel has a
// header with the category name and a plus/minus cross, the module rows below it,
// and per module settings that open in place. Left click toggles a module, right
// click on a header folds the panel away, right click on a module row opens its
// settings, and the header drags the panel.
//
// The constants below are Horion's own (its ClickGui.cpp: textSize 1.0 at a 10px
// font, textPaddingX 2, textPaddingY 1, categoryMargin 0.5, paddingRight 13.5),
// scaled to this interface by kScale, which follows the interface scale setting.
//
// Everything here is drawn with ImDrawList and goes through Theme's primitives,
// so it follows the same 0.5px line snapping as the rest of the menu.
//

#include <string>
#include <vector>

namespace HorionGui
{
    // Draws every category panel. `anim` fades the whole menu in and out;
    // `scale` is the interface scale (1 = the size Horion itself uses at 1080p).
    void onRender(float anim, float scale);

    // Called from the click gui's key handler so the number row can jump to a
    // panel the way Horion's tab strip does. Returns false when the key is not
    // a panel shortcut.
    bool onKey(int vk);

    // Forgets the saved panel positions (used when the interface scale changes).
    void resetLayout();

    // How many categories are drawn.
    int panelCount();
} // namespace HorionGui
