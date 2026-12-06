#include "Glide.hpp"

#include <cstdio>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/Keyboard.hpp>

void Glide::onEnable()
{
    mEffective = mValue.mValue;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Glide::onBaseTick>(this);
}

void Glide::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Glide::onBaseTick>(this);
}

//
// Horion's glide is exactly this: take the setting, add 0.2 while space is held,
// subtract 0.2 while sneak is held, and write the result to velocity.y every
// tick. There is no gravity term at all, so a positive value climbs.
//
void Glide::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    mEffective = mValue.mValue;

    auto* ci = ClientInstance::get();
    if (ci && ci->getScreenName() == "hud_screen")
    {
        if (Keyboard::mPressedKeys[VK_SPACE]) mEffective += 0.2f;
        if (Keyboard::mPressedKeys[VK_SHIFT]) mEffective -= 0.2f;
    }

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    state->mVelocity.y = mEffective;
}
