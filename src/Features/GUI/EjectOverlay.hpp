#pragma once
//
// EjectOverlay.hpp - the "hold to eject" progress overlay.
//
// Holding CTRL+L for 1.5 seconds ejects the client. While the keys are held the
// overlay draws a centred card with a ring that fills up, so there is never any
// doubt about whether the eject is going to happen.
//

#include <atomic>

namespace EjectOverlay
{
    // Called from KeyHook (the window procedure thread). Updates the hold state
    // with atomics only - the render thread must never touch the keyboard map,
    // it is an unordered_map that the window procedure rehashes while the mouse
    // and keyboard are used.
    void onKey(int vk, bool down);

    // Called every frame, draws the overlay and fires the eject.
    void onRender();

    // True while the eject keys are held down.
    bool isHolding();

    // Cancels the hold, called when the keys are released or on shutdown.
    void reset();
} // namespace EjectOverlay
