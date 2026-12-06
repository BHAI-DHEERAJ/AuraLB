#include "Glide.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Glide::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Glide::onBaseTick>(this);
}

void Glide::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Glide::onBaseTick>(this);
}

void Glide::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (player->isOnGround()) return;

    if (mOnlyWhileSneaking.mValue)
    {
        auto* input = player->getMoveInputComponent();
        if (!input || !input->isSneaking()) return;
    }

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    // a constant downward speed replaces gravity, the movement keys add drift
    state->mVelocity.y = -mFallSpeed.mValue;

    if (!Keyboard::isUsingMoveKeys()) return;

    if (auto* rotation = player->getActorRotationComponent())
    {
        const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
        state->mVelocity.x = motion.x;
        state->mVelocity.z = motion.y;
    }
}
