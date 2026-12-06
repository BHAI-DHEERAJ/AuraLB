#include "Fly.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <SDK/Minecraft/Network/PacketID.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Fly::onEnable()
{
    mGlideFriction = 1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Fly::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &Fly::onPacketOut>(this);
}

void Fly::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Fly::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &Fly::onPacketOut>(this);

    if (mTimer.mValue)
        if (auto* ci = ClientInstance::get())
            if (auto* sim = ci->getMinecraftSim())
                sim->setSimTimer(20.f);
}

void Fly::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    auto* input = player->getMoveInputComponent();
    if (!state || !rotation || !input) return;

    // movement direction relative to the camera yaw
    glm::vec2 motion(0.f, 0.f);
    if (Keyboard::isUsingMoveKeys())
    {
        const glm::vec2 calc = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
        motion = calc;
    }

    const bool up = input->isJumping();
    const bool down = input->isSneaking();

    switch (mMode.mValue)
    {
    case Mode::Velocity:
    {
        float vy = 0.f;
        if (up) vy = mVerticalSpeed.mValue;
        else if (down) vy = -mVerticalSpeed.mValue;
        else if (!player->isOnGround() || !motion.x && !motion.y) vy = 0.f;
        state->mVelocity = glm::vec3(motion.x, vy, motion.y);
        break;
    }
    case Mode::Jump:
    {
        // keep the vanilla jump arc alive by jumping again before landing
        state->mVelocity.x = motion.x;
        state->mVelocity.z = motion.y;
        if (NOW - mLastJump > 90)
        {
            const bool onGround = player->isOnGround();
            player->setOnGround(true);
            player->jumpFromGround();
            player->setOnGround(onGround);
            mLastJump = NOW;
        }
        if (up) state->mVelocity.y = mVerticalSpeed.mValue;
        else if (down) state->mVelocity.y = -mVerticalSpeed.mValue;
        break;
    }
    case Mode::Glide:
    {
        mGlideFriction *= 0.995f;
        if (player->isOnGround()) mGlideFriction = 1.f;
        state->mVelocity.x = motion.x * mGlideFriction;
        state->mVelocity.z = motion.y * mGlideFriction;
        if (up) state->mVelocity.y = mVerticalSpeed.mValue;
        else if (down) state->mVelocity.y = -mVerticalSpeed.mValue;
        else if (state->mVelocity.y < 0.f) state->mVelocity.y *= 0.6f;
        break;
    }
    }

    if (mTimer.mValue)
        if (auto* sim = ClientInstance::get()->getMinecraftSim())
            sim->setSimTimer(mTimerSpeed.mValue);
}

void Fly::onPacketOut(PacketOutEvent& event)
{
    if (mMode.mValue != Mode::Glide) return;
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    auto* packet = event.getPacket<PlayerAuthInputPacket>();
    if (!packet) return;

    // pretend to be gliding so the server accepts the slow descent
    packet->mInputData |= AuthInputAction::START_GLIDING;
    packet->mInputData &= ~AuthInputAction::STOP_GLIDING;
}
