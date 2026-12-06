#include "Blink.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

void Blink::onEnable()
{
    mHolding = false;
    mBurstStart = 0;
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &Blink::onPacketOut>(this);
}

void Blink::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &Blink::onPacketOut>(this);
    mHolding = false;
}

void Blink::onPacketOut(PacketOutEvent& event)
{
    if (!event.mPacket) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    const uint64_t now = NOW;

    // hold the movement packets for the delay, then let exactly one through so
    // the server snaps you to the new position instead of dragging you there
    if (!mHolding)
    {
        mHolding = true;
        mBurstStart = now;
        event.cancel();
        return;
    }

    if (now - mBurstStart < static_cast<uint64_t>(mDelay.mValue))
    {
        event.cancel();
        return;
    }

    mHolding = false;
    if (mNotify.mValue) ChatUtils::displayClientMessage("§7Blink: §freleased");
}
