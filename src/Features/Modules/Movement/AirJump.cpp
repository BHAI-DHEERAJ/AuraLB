#include "AirJump.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void AirJump::onEnable()
{
    mLastJump = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AirJump::onBaseTick>(this);
}

void AirJump::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AirJump::onBaseTick>(this);
}

void AirJump::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // Horion's legacy mode just keeps the on-ground flag set: the movement code
    // then lets you jump as if you were standing on something.
    if (mLegacy.mValue)
    {
        player->setOnGround(true);
        return;
    }

    if (mHoldSpace.mValue)
    {
        auto* input = player->getMoveInputComponent();
        if (!input || !input->isJumping()) return;
    }

    if (NOW - mLastJump < static_cast<uint64_t>(mDelay.mValue)) return;
    mLastJump = NOW;

    // jumping from the ground while pretending to be grounded works in the air
    // as well, the movement component only checks the flag before jumping
    const bool wasOnGround = player->isOnGround();
    player->setOnGround(true);
    player->jumpFromGround();
    player->setOnGround(wasOnGround);
}
