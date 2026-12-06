#include "Spammer.hpp"

#include <algorithm>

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
    if (NOW - mLastMessage < static_cast<uint64_t>(mDelay.mValue)) return;

    const int index = std::clamp(mMessage.mValue, 0, static_cast<int>(mMessage.mValues.size()) - 1);
    if (mMessage.mValues.empty()) return;

    mLastMessage = NOW;
    // the message is sent as a normal chat packet, so the server sees it as
    // something the player typed
    PacketUtils::sendChatMessage(mMessage.mValues[index]);
}
