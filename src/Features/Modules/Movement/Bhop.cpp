#include "Bhop.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Bhop::onEnable()
{
    mLastJump = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Bhop::onBaseTick>(this);
}

void Bhop::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Bhop::onBaseTick>(this);
}

void Bhop::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    auto* input = player->getMoveInputComponent();
    if (!state || !rotation || !input) return;

    const bool moving = Keyboard::isUsingMoveKeys();
    if (mOnlyMoving.mValue && !moving) return;

    if (player->isOnGround())
    {
        if (NOW - mLastJump < static_cast<uint64_t>(mJumpDelay.mValue)) return;

        const bool wantsJump = mAutoJump.mValue || input->isJumping();
        if (wantsJump)
        {
            player->setOnGround(true);
            player->jumpFromGround();
            mLastJump = NOW;
        }
    }

    if (!moving) return;

    // keep the vanilla momentum but top it up to the requested speed
    const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
    state->mVelocity.x = motion.x;
    state->mVelocity.z = motion.y;
}
