#include "AntiImmobile.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>

//
// The immobile flag is the one that locks movement input. Clearing the lock every
// tick is enough to keep moving, which is all Horion's module does.
//
void AntiImmobile::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AntiImmobile::onBaseTick>(this);
}

void AntiImmobile::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AntiImmobile::onBaseTick>(this);
}

void AntiImmobile::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* input = player->getMoveInputComponent();
    if (!input) return;

    // Some servers freeze a player by zeroing the movement input every tick.
    // The raw input component still holds what the keys say, so copying it back
    // is what keeps the player moving; Horion clears the immobile flag that the
    // game reads at the same point in its tick.
    auto* raw = player->getRawMoveInputComponent();
    if (raw) input->mMove = raw->mRawMove;
}
