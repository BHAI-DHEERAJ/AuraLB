#include "Criticals.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MobHurtTimeComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>

void Criticals::onEnable()
{
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &Criticals::onPacketOut>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Criticals::onBaseTick>(this);
}

void Criticals::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &Criticals::onPacketOut>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Criticals::onBaseTick>(this);
}

void Criticals::onPacketOut(PacketOutEvent& event)
{
    if (mMode.mValue != Mode::Packet) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
    if (!player) return;

    if (mHurtTime.mValue)
    {
        auto* hurt = player->getMobHurtTimeComponent();
        if (!hurt || hurt->mHurtTime <= 0) return;
    }

    auto* packet = event.getPacket<PlayerAuthInputPacket>();
    if (!packet) return;

    // The server checks the delta of the position in the auth input to decide if
    // the player is falling. A downward delta while the client stays on the
    // ground makes the hit register as a critical hit.
    if (player->isOnGround())
    {
        packet->mPosDelta.y = -0.07840000092983246f;
        packet->mInputData |= AuthInputAction::JUMPING;
        packet->mInputData |= AuthInputAction::JUMP_DOWN;
    }
}

void Criticals::onBaseTick(BaseTickEvent& event)
{
    if (mMode.mValue != Mode::Jump) return;

    auto* player = event.mActor;
    if (!player || !player->isOnGround()) return;

    if (mHurtTime.mValue)
    {
        auto* hurt = player->getMobHurtTimeComponent();
        if (!hurt || hurt->mHurtTime <= 0) return;
    }

    static uint64_t lastJump = 0;
    if (NOW - lastJump < 250) return;
    lastJump = NOW;

    player->setOnGround(true);
    player->jumpFromGround();
}
