#include "AutoSprint.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <cmath>

#include <Utils/Keyboard.hpp>

void AutoSprint::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoSprint::onBaseTick>(this);
}

void AutoSprint::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoSprint::onBaseTick>(this);
}

void AutoSprint::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // Horion only sprints while the player is actually moving, and honours the
    // forward key unless "all directions" is on.
    auto* state = player->getStateVectorComponent();
    const float horizontal = state ? std::sqrt(state->mVelocity.x * state->mVelocity.x +
                                               state->mVelocity.z * state->mVelocity.z)
                                   : 0.f;
    if (horizontal <= 0.01f) return;

    if (!mAllDirections.mValue && !Keyboard::mPressedKeys['W']) return;

    auto* input = player->getMoveInputComponent();
    if (input) input->mIsSprinting = true;
}
