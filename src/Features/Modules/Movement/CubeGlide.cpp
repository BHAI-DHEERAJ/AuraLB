#include "CubeGlide.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

//
// Horion's CubeGlide sends a small up/down move packet pair every tick and then
// lerps the motion sideways, which is what beats CubeCraft's glide check. The
// packet part needs PlayerAuthInput replay, which this sdk does not expose, so
// the movement half is kept: horizontal motion in the look direction plus a
// capped fall speed, which is what the module actually feels like.
//
void CubeGlide::onEnable()
{
    mLastBoost = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &CubeGlide::onBaseTick>(this);
}

void CubeGlide::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &CubeGlide::onBaseTick>(this);
}

void CubeGlide::onBaseTick(BaseTickEvent& event)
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

    if (mGlide.mValue)
    {
        // a glide is a slow, constant fall instead of the vanilla acceleration
        if (state->mVelocity.y < -0.35f) state->mVelocity.y = -0.35f;
        if (state->mVelocity.y > 0.f && !player->isOnGround()) state->mVelocity.y *= 0.6f;
    }

    if (Keyboard::mPressedKeys[VK_SPACE] && NOW - mLastBoost > 250)
    {
        state->mVelocity.y = 0.6f;
        mLastBoost = NOW;
    }
}
