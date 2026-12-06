#include "NoFall.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>

void NoFall::onEnable()
{
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &NoFall::onPacketOut>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &NoFall::onBaseTick>(this);
}

void NoFall::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &NoFall::onPacketOut>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &NoFall::onBaseTick>(this);
}

void NoFall::onPacketOut(PacketOutEvent& event)
{
    if (mMode.mValue != Mode::Spoof) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
    if (!player || player->isOnGround()) return;
    if (player->getFallDistance() < 2.5f) return;

    auto* packet = event.getPacket<PlayerAuthInputPacket>();
    if (!packet) return;

    // pretend to be on the ground so the server resets the fall distance
    packet->mInputData |= AuthInputAction::VERTICAL_COLLISION;
}

void NoFall::onBaseTick(BaseTickEvent& event)
{
    if (mMode.mValue != Mode::Reset) return;

    auto* player = event.mActor;
    if (!player || player->isOnGround()) return;

    player->setFallDistance(0.f);
}
