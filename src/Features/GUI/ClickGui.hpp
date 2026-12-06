#pragma once
//
// ClickGui.hpp - the in-game menu.
//
// This is a port of Horion's click gui / tab gui look:
//
//   +--------+-----------------------------------------------+
//   | Combat |  Aimbot                    [+]                |
//   | Visual |  AutoArmor                                    |
//   | Movem. |  KillAura                  [+]                |
//   | Player |    Range        6.0        |=================| |
//   | World  |    Players Only            [x]                |
//   | Misc   |  Reach                                        |
//   +--------+-----------------------------------------------+
//
// One dark window, a tab strip on the left, a flat module list on the right.
// Left click toggles a module, right click opens its settings, the little cross
// in the corner is the same thing. The window is always kept inside the screen.
//
// INSERT opens and closes it by default (configurable through gSettings.mKey).
// While it is open the mouse is released and the game does not receive input.
//

#include <string>

class Module;
class Setting;

namespace ClickGui
{
    struct Settings
    {
        int mKey = VK_INSERT;    // menu toggle (Horion uses INSERT)
        float mBlur = 0.f;       // background blur strength, off by default like Horion
        float mScale = 1.f;      // interface scale
        bool mShowBinds = true;  // show the keybind of a module next to its name
        bool mTooltips = true;   // show the module description at the bottom
    };

    extern Settings gSettings;

    void init();
    void shutdown();

    // Returns true when the menu wants the keyboard/mouse (the game should not
    // receive input while this is true).
    bool isOpen();
    void setOpen(bool open);
    void toggle();
    [[nodiscard]] bool isBindingKey();

    // Called from WndProcHook for WM_KEYDOWN / WM_KEYUP.
    void onKey(int vk, bool down);
    void onRender();

    // Renders the arraylist of enabled modules (drawn when the menu is closed).
    void renderArrayList();

} // namespace ClickGui
