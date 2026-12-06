#include "Spammer.hpp"

#include <algorithm>
#include <cstdlib>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Utils/GameUtils/PacketUtils.hpp>

void Spammer::onEnable()
{
    mLastMessage = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Spammer::onBaseTick>(this);
}

void Spammer::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Spammer::onBaseTick>(this);
}

void Spammer::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    // Horion counts the delay in ticks (delay * 20), which is the same as the
    // seconds setting here
    if (NOW - mLastMessage < static_cast<uint64_t>(mDelay.mValue * 1000.f)) return;

    const int index = std::clamp(mMessage.mValue, 0, static_cast<int>(mMessage.mValues.size()) - 1);
    if (mMessage.mValues.empty()) return;

    mLastMessage = NOW;

    std::string text = mMessage.mValues[index];
    if (mBypass.mValue)
    {
        // Horion appends " | " and a random string so the filter sees a new line
        static const char* alphabet = "abcdefghijklmnopqrstuvwxyz0123456789";
        std::string suffix;
        const int length = std::clamp(static_cast<int>(mLength.mValue), 1, 60);
        for (int i = 0; i < length; ++i) suffix += alphabet[rand() % 36];
        text += " | " + suffix;
    }

    // the message is sent as a normal chat packet, so the server sees it as
    // something the player typed
    PacketUtils::sendChatMessage(text);
}
