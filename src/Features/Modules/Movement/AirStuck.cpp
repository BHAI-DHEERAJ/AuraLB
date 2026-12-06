#include "AirStuck.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>

//
// Horion's AirStuck just zeroes the velocity every tick. Doing only that lets
// gravity and knockback rebuild it a moment later, so the position is pinned too
// (the same way Horion's Freecam keeps the body still).
//
void AirStuck::onEnable()
{
    mHasPos = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AirStuck::onBaseTick>(this);
}

void AirStuck::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AirStuck::onBaseTick>(this);
    mHasPos = false;
}

void AirStuck::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    if (!mHasPos)
    {
        mPos = state->mPos;
        mHasPos = true;
    }

    state->mVelocity = glm::vec3(0.f);
    if (mFreezePosition.mValue) state->mPos = mPos;
}
