#include "AntiAFK.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>

void AntiAFK::onEnable()
{
    mLastAction = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AntiAFK::onBaseTick>(this);
}

void AntiAFK::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AntiAFK::onBaseTick>(this);
}

void AntiAFK::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (NOW - mLastAction < static_cast<uint64_t>(mInterval.mValue)) return;
    mLastAction = NOW;

    if (mJump.mValue)
    {
        // the game only jumps when it thinks the player is on the ground
        const bool onGround = player->isOnGround();
        player->setOnGround(true);
        player->jumpFromGround();
        player->setOnGround(onGround);
    }
    else if (auto* input = player->getMoveInputComponent())
    {
        input->setSneaking(!input->isSneaking());
    }

    if (mRotate.mValue)
        if (auto* rotation = player->getActorRotationComponent()) rotation->mYaw += 35.f;
}
