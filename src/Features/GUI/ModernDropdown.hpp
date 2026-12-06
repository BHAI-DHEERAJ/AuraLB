#pragma once
//
// ModernDropdown.hpp - the dropdown click gui.
//
// One rounded card per category, laid out in a row across the top of the
// screen. Clicking a module toggles it, right clicking a module expands its
// settings underneath it, and every panel can be dragged around by its header
// and scrolled with the wheel.
//
// The look follows the Solstice / Tozic dropdown: dark cards with rounded
// bottoms, pill switches on the right of every row, a soft accent glow at the
// bottom of the screen and a blurred backdrop.
//

#include <string>
#include <vector>

#include <imgui.h>

class Module;
class Setting;

namespace ModernGui
{
    // Where one category card lives and how it animates.
    struct Panel
    {
        float mX = 0.f;
        float mY = 0.f;
        bool mExtended = true;
        bool mWasExtended = true;
        float mScrollTarget = 0.f;
        float mScroll = 0.f;
        bool mDragging = false;
        ImVec2 mDragOffset{};
    };

    // The panel the user is currently dragging, -1 when none.
    extern int gDraggingPanel;

    void init();
    void shutdown();

    // True while waiting for a key to bind a module or a bool setting.
    [[nodiscard]] bool isBinding();
    void cancelBinding();

    // Keyboard input while the menu is open. Returns true when the key was
    // consumed (binding, or typing into a text setting).
    bool onKey(int vk, bool down);

    // Draws and reacts to the mouse. `animation` is 0..1 open progress.
    void onRender(float animation, float inScale, int scrollDirection, float blur, float midclickRounding);

    // Resets every panel back to its default centred position.
    void resetLayout();
} // namespace ModernGui
