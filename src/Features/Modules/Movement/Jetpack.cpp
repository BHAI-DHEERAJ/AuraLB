#include "Jetpack.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Jetpack::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Jetpack::onBaseTick>(this);
}

void Jetpack::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Jetpack::onBaseTick>(this);
}

void Jetpack::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!state || !rotation) return;

    glm::vec2 motion(0.f, 0.f);
    if (Keyboard::isUsingMoveKeys()) motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);

    state->mVelocity.x = motion.x;
    state->mVelocity.z = motion.y;

    if (Keyboard::mPressedKeys[VK_SPACE])
    {
        const float thrust = mBypass.mValue ? mThrust.mValue * 0.5f : mThrust.mValue;
        state->mVelocity.y = thrust;
        // the game needs the ground flag clear to keep the flight going
        player->setOnGround(false);
    }
    else if (state->mVelocity.y > 0.f && !mBypass.mValue)
    {
        state->mVelocity.y *= 0.9f;
    }
}
