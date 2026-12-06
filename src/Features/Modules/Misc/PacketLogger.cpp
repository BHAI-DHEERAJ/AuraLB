#include "PacketLogger.hpp"

#include <algorithm>

#include <magic_enum.hpp>
#include <spdlog/spdlog.h>

#include <Features/FeatureManager.hpp>
#include <Features/Events/PacketInEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Network/Packets/Packet.hpp>

void PacketLogger::onEnable()
{
    mInCount = 0;
    mOutCount = 0;
    gFeatureManager->mDispatcher->listen<PacketInEvent, &PacketLogger::onPacketIn>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &PacketLogger::onPacketOut>(this);
}

void PacketLogger::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &PacketLogger::onPacketIn>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &PacketLogger::onPacketOut>(this);
}

void PacketLogger::onPacketIn(PacketInEvent& event)
{
    if (!mIncoming.mValue || !event.mPacket) return;

    ++mInCount;
    const int every = std::max(1, static_cast<int>(mEvery.mValue));
    if (mInCount % every != 0) return;

    spdlog::info("[in] {} ({} logged)", magic_enum::enum_name(event.mPacket->getId()), mInCount);
}

void PacketLogger::onPacketOut(PacketOutEvent& event)
{
    if (!mOutgoing.mValue || !event.mPacket) return;

    ++mOutCount;
    const int every = std::max(1, static_cast<int>(mEvery.mValue));
    if (mOutCount % every != 0) return;

    spdlog::info("[out] {} ({} logged)", magic_enum::enum_name(event.mPacket->getId()), mOutCount);
}
