#pragma once
//
// ClickGui.hpp - the in-game menu.
//
// Two looks live behind this one namespace:
//
//   Dropdown (default)
//       One rounded card per category laid out across the top of the screen,
//       the Solstice / Tozic look. Cards drag by their header, scroll with the
//       wheel, expand settings underneath a module, and use pill switches.
//
//   Horion
//       A single flat window with a category strip on the left and a plain
//       module list on the right, the original port.
//
// Both share the same input handling: left click toggles, right click opens
// settings, middle click binds, and the window is always kept inside the
// screen.
//
// INSERT opens and closes it by default (configurable through gSettings.mKey).
// While it is open the mouse is released and the game does not receive input.
//

#include <string>

class Module;
class Setting;

namespace ClickGui
{
    // Two menu looks. Dropdown is the default (Solstice style cards), Horion
    // is the original flat single-window list kept as an option.
    enum class Style
    {
        Dropdown,
        Horion,
    };

    struct Settings
    {
        Style mStyle = Style::Dropdown;
        int mKey = VK_INSERT;    // menu toggle (Horion uses INSERT)
        float mBlur = 5.f;       // backdrop blur strength (dropdown style)
        float mScale = 1.f;      // interface scale
        bool mShowBinds = true;  // show the keybind of a module next to its name
        bool mTooltips = true;   // show the module description of the hovered row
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

    // Menu look, persisted in the preferences (0 = dropdown, 1 = Horion).
    void setStyleFromIndex(int index);
    int styleCount();
    const char* styleName(int index);

    // Renders the arraylist of enabled modules (drawn when the menu is closed).
    void renderArrayList();

} // namespace ClickGui
