#include "Spider.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>

void Spider::onEnable()
{
    mLastClimb = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Spider::onBaseTick>(this);
}

void Spider::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Spider::onBaseTick>(this);
}

void Spider::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // only climb while actually hugging a wall, the game keeps a flag for that
    if (!player->isCollidingHorizontal()) return;
    if (NOW - mLastClimb < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    mLastClimb = NOW;
    state->mVelocity.y = mSpeed.mValue;
}
