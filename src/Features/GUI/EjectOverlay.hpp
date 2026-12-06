#pragma once
//
// EjectOverlay.hpp - the "hold to eject" progress overlay.
//
// Holding CTRL+L for 1.5 seconds ejects the client. While the keys are held the
// overlay draws a centred card with a ring that fills up, so there is never any
// doubt about whether the eject is going to happen.
//

namespace EjectOverlay
{
    // Called every frame with the current hold state.
    void onRender();

    // True while the eject keys are held down (used to swallow CTRL+L).
    bool isHolding();

    // Cancels the hold, called when the keys are released or on shutdown.
    void reset();
} // namespace EjectOverlay
