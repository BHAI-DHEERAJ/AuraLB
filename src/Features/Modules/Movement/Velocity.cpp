#include "Velocity.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketInEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/SetActorMotionPacket.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void Velocity::onEnable()
{
    mLastHit = 0;
    gFeatureManager->mDispatcher->listen<PacketInEvent, &Velocity::onPacketIn>(this);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Velocity::onBaseTick>(this);
}

void Velocity::onDisable()
{
    gFeatureManager->mDispatcher->deafen<PacketInEvent, &Velocity::onPacketIn>(this);
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Velocity::onBaseTick>(this);
}

void Velocity::onPacketIn(PacketInEvent& event)
{
    if (event.mPacket->getId() != PacketID::SetActorMotion) return;

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    auto* packet = event.getPacket<SetActorMotionPacket>();
    if (!packet || packet->mRuntimeID != player->getRuntimeID()) return;

    // the server sends the knockback as actor motion, scale it down before the
    // client applies it
    packet->mMotion.x *= mHorizontal.mValue / 100.f;
    packet->mMotion.z *= mHorizontal.mValue / 100.f;
    packet->mMotion.y *= mVertical.mValue / 100.f;

    mLastHit = NOW;
    if (mNotify.mValue) spdlog::info("[Velocity] modified knockback");
}

void Velocity::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // Some servers apply knockback locally as well, so keep the velocity clamped
    // for a couple of ticks after being hit.
    if (!mLastHit || NOW - mLastHit > 120) return;
    if (mOnlyCombat.mValue && NOW - mLastHit > 120) return;

    auto* state = player->getStateVectorComponent();
    if (!state) return;
    state->mVelocity.x *= mHorizontal.mValue / 100.f;
    state->mVelocity.z *= mHorizontal.mValue / 100.f;
}
