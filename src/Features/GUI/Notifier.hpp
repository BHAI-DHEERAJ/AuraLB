#pragma once
//
// Notifier.hpp - the on screen toast list.
//
// Notifications are queued by NotifyUtils::notify() and drawn on top of the
// game, no matter whether the menu is open or closed. When the queue is empty
// every frame is free, so the render path costs nothing while idle.
//

#include <mutex>
#include <string>
#include <vector>

#include <Features/Events/NotifyEvent.hpp>

namespace Notifier
{
    void init();
    void shutdown();

    // Adds a toast. Safe to call from any thread (the tick thread and the
    // render thread both push notifications), the queue is guarded by a lock.
    void push(const std::string& message, Notification::Type type, float duration);

    // Called every frame from D3DHook, after the click gui.
    void onRender();

    // True while at least one toast is alive.
    bool isVisible();

    // Clears everything (used on eject).
    void clear();
} // namespace Notifier
