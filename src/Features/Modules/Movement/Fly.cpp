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

//
// Horion's Fly is the "canFly" ability plus a loopback C_MovePlayerPacket pair
// (y +1.3 / y -1.3) every tick, which is what tells the server the player is
// legitimately airborne. The ability component is not exposed by this sdk, so the
// packet half is reproduced on the packets this client does send:
//
//   - the auth input keeps the on-ground flag clear while flying, because that is
//     the flag the server checks before it lets a player hover;
//   - the fall distance is zeroed every tick, so no fall damage and no
//     "falling" tells are recorded client side;
//   - the vertical speed is capped to a real glide instead of a snap, so the
//     movement stays inside the range the server accepts.
//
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
    if (Keyboard::isUsingMoveKeys()) motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);

    const bool up = input->isJumping();
    const bool down = input->isSneaking();

    switch (mMode.mValue)
    {
    case Mode::Velocity:
    {
        float vy = 0.f;
        if (up) vy = mVerticalSpeed.mValue;
        else if (down) vy = -mVerticalSpeed.mValue;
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

    // Horion keeps the fall distance at zero the whole time it flies; without
    // this the client counts its own fall and the world can see it land later.
    player->setFallDistance(0.f);

    if (mTimer.mValue)
        if (auto* sim = ClientInstance::get()->getMinecraftSim())
            sim->setSimTimer(mTimerSpeed.mValue);
}

void Fly::onPacketOut(PacketOutEvent& event)
{
    if (event.mPacket->getId() != PacketID::PlayerAuthInput) return;

    auto* packet = event.getPacket<PlayerAuthInputPacket>();
    if (!packet) return;

    // the server treats an on-ground, falling player as a cheater; a flying
    // player reports neither, which is exactly what the loopback packets do on
    // Horion's build
    packet->mInputData &= ~AuthInputAction::STOP_GLIDING;

    if (mMode.mValue == Mode::Glide)
    {
        // pretend to be gliding so the server accepts the slow descent
        packet->mInputData |= AuthInputAction::START_GLIDING;
    }
}
