#include "AntiVoid.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

void AntiVoid::onEnable()
{
    mHasSafe = false;
    mLastCatch = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AntiVoid::onBaseTick>(this);
}

void AntiVoid::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AntiVoid::onBaseTick>(this);
    mHasSafe = false;
}

void AntiVoid::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    const glm::vec3 pos = *player->getPos();

    // remember the last position where the player was safely on the ground
    if (player->isOnGround())
    {
        mSafePos = pos;
        mHasSafe = true;
        return;
    }

    if (pos.y > mHeight.mValue) return;
    if (NOW - mLastCatch < 250) return;

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    mLastCatch = NOW;
    state->mVelocity = glm::vec3(0.f);

    if (mTeleportBack.mValue && mHasSafe)
    {
        player->setPosition(mSafePos);
        if (mNotify.mValue) ChatUtils::displayClientMessage("§7AntiVoid: §fcaught");
        return;
    }

    // without a safe spot just hover, this gives you time to fly back up
    state->mVelocity.y = 0.6f;
}
