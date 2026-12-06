#include "EntityFly.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/CrashGuard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

//
// The vehicle is found by scanning the nearby actors for the one whose position
// is under the player: Bedrock does not expose a "riding" getter in this sdk, so
// the closest boat/minecart/animal directly below the player is used. That is
// also the only case this module is meant for (you are sitting on it).
//
Actor* EntityFly::ridingActor(Actor* player)
{
    if (!player) return nullptr;

    auto* ci = ClientInstance::get();
    auto* level = player->getLevel();
    if (!ci || !level) return nullptr;

    const glm::vec3 myPos = *player->getPos();
    Actor* best = nullptr;
    float bestDistance = 3.2f; // how far under the player the vehicle can sit

    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor || actor == player) continue;
        auto* type = actor->getActorTypeComponent();
        if (!type) continue;

        const auto value = static_cast<uint32_t>(type->mType);
        const bool isBoat = value == static_cast<uint32_t>(ActorType::BoatRideable) ||
                            value == static_cast<uint32_t>(ActorType::ChestBoatRideable);
        const bool isMinecart = (value & static_cast<uint32_t>(ActorType::Minecart)) != 0;
        const bool isAnimal = (value & static_cast<uint32_t>(ActorType::Animal)) != 0;
        if (!isBoat && !isMinecart && !isAnimal) continue;

        const glm::vec3 pos = *actor->getPos();
        const float horizontal = std::sqrt((pos.x - myPos.x) * (pos.x - myPos.x) + (pos.z - myPos.z) * (pos.z - myPos.z));
        const float vertical = myPos.y - pos.y;
        if (horizontal > 1.6f) continue;
        if (vertical < -0.6f || vertical > bestDistance) continue;

        const float distance = horizontal + std::fabs(vertical);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = actor;
        }
    }

    return best;
}

void EntityFly::onEnable()
{
    mHasPos = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &EntityFly::onBaseTick>(this);
    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (ridingActor(player)) ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7EntityFly: §fdriving the vehicle you sit in");
}

void EntityFly::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &EntityFly::onBaseTick>(this);
    mHasPos = false;
}

void EntityFly::onBaseTick(BaseTickEvent& event)
{
    // Entity components on a vehicle are frequently null (boats have no move
    // input, minecarts no state vector on the client at times), so every single
    // access is guarded. An access violation here used to take the whole game
    // down through the exception filter.
    CrashGuard::run("EntityFly tick", [this, &event]() { tick(event); });
}

void EntityFly::tick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    Actor* vehicle = ridingActor(player);
    if (!vehicle)
    {
        mHasPos = false;
        return;
    }

    auto* state = vehicle->getStateVectorComponent();
    if (!state) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    // movement in the direction the player is looking
    glm::vec2 motion(0.f, 0.f);
    if (Keyboard::isUsingMoveKeys()) motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);

    auto* input = player->getMoveInputComponent();
    const bool up = input ? input->isJumping() : Keyboard::mPressedKeys[VK_SPACE];
    const bool down = input ? input->isSneaking() : Keyboard::mPressedKeys[VK_SHIFT];

    const bool moving = motion.x != 0.f || motion.y != 0.f || up || down;

    switch (mMode.mValue)
    {
    case Mode::Velocity:
    {
        state->mVelocity.x = motion.x;
        state->mVelocity.z = motion.y;
        if (up) state->mVelocity.y = mVertical.mValue;
        else if (down) state->mVelocity.y = -mVertical.mValue;
        else state->mVelocity.y = mGlide.mValue ? 0.f : state->mVelocity.y;
        break;
    }
    case Mode::Position:
    {
        if (!mHasPos)
        {
            mPos = *vehicle->getPos();
            mHasPos = true;
        }
        mPos.x += motion.x;
        mPos.z += motion.y;
        if (up) mPos.y += mVertical.mValue;
        if (down) mPos.y -= mVertical.mValue;
        if (!moving && !mGlide.mValue) mPos.y -= 0.08f; // let it settle when not gliding

        vehicle->setPosition(mPos);
        state->mVelocity = glm::vec3(0.f);
        break;
    }
    }

    // Horion's entity fly keeps the vehicle out of the fall-damage path the whole
    // time; without this the client records a fall for the vehicle and the world
    // sees the landing as a tell.
    vehicle->setFallDistance(0.f);
    player->setFallDistance(0.f);
    vehicle->setOnGround(false);
}
