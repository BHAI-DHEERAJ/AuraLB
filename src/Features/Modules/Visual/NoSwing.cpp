#include "NoSwing.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>

void NoSwing::onEnable()
{
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &NoSwing::onPacketOut>(this);
}

void NoSwing::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &NoSwing::onPacketOut>(this);
}

void NoSwing::onPacketOut(PacketOutEvent& event)
{
    if (!event.mPacket) return;
    if (event.mPacket->getId() != PacketID::Animate) return;

    // cancelling the animate packet stops the swing for everyone else as well
    if (!mClientSide.mValue) event.cancel();
}
