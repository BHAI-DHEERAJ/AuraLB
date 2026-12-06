#include "HighJump.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>

void HighJump::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &HighJump::onBaseTick>(this);
}

void HighJump::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &HighJump::onBaseTick>(this);
}

void HighJump::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* input = player->getMoveInputComponent();
    if (!state || !input) return;

    if (!player->isOnGround()) return;
    if (!mAutoJump.mValue && !input->isJumping()) return;

    // the vanilla jump sets the velocity to ~0.42, everything above that is a
    // higher jump. The normal jump is still triggered so the game plays along
    player->setOnGround(true);
    player->jumpFromGround();
    state->mVelocity.y = mHeight.mValue;
}
