#include "ChatSuffix.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/ChatEvent.hpp>

void ChatSuffix::onEnable()
{
    gFeatureManager->mDispatcher->listen<ChatEvent, &ChatSuffix::onChat>(this);
}

void ChatSuffix::onDisable()
{
    gFeatureManager->mDispatcher->deafen<ChatEvent, &ChatSuffix::onChat>(this);
}

void ChatSuffix::onChat(ChatEvent& event)
{
    std::string message = event.getMessage();
    if (message.empty()) return;
    // never touch client commands
    if (message[0] == '.' || message[0] == '/') return;

    const int style = std::clamp(mStyle.mValue, 0, 3);

    std::string suffix;
    switch (style)
    {
    case 0: suffix = " | auralb"; break;
    case 1: suffix = " > auralb"; break;
    case 2: suffix = " [auralb]"; break;
    default: suffix = " | auralb"; break;
    }

    event.setMessage(message + suffix);
}
