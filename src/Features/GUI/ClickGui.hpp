#pragma once
//
// ClickGui.hpp - the in-game menu.
//
// The menu is opened and closed with a key (shift by default) and is drawn on
// top of the game with the ImGui background draw list. It is not a Module, it
// lives next to the ModuleManager so that it can be opened even when no module
// is enabled.
//

#include <string>

class Module;
class Setting;

namespace ClickGui
{
    struct Settings
    {
        int mKey = VK_SHIFT;     // menu toggle
        float mBlur = 4.f;       // background blur strength
        float mScale = 1.f;      // interface scale
        bool mShowBinds = true;  // show the keybind chips in the module rows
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
