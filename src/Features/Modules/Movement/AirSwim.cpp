#include "AirSwim.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>

void AirSwim::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AirSwim::onBaseTick>(this);
}

void AirSwim::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AirSwim::onBaseTick>(this);
}

void AirSwim::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* input = player->getMoveInputComponent();
    if (!state || !input) return;

    // the jump key swims up, the sneak key sinks, otherwise you hover
    if (input->isJumping()) state->mVelocity.y = mSpeed.mValue;
    else if (input->isSneaking()) state->mVelocity.y = -mSink.mValue;
    else state->mVelocity.y = 0.f;
}
