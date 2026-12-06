#include "NoPacket.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>

void NoPacket::onEnable()
{
    mLastDrop = 0;
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &NoPacket::onPacketOut>(this);
}

void NoPacket::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &NoPacket::onPacketOut>(this);
}

void NoPacket::onPacketOut(PacketOutEvent& event)
{
    if (!event.mPacket) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;
    if (!mRotations.mValue && !mMovement.mValue) return;

    // the packet is dropped on an interval so the server still receives enough
    // input to keep the player alive
    if (NOW - mLastDrop < static_cast<uint64_t>(mDelay.mValue)) return;

    mLastDrop = NOW;
    event.cancel();
}
