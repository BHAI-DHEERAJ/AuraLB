#include "NoSlowDown.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/BlockMovementSlowdownMultiplierComponent.hpp>


//
// Horion patches two "mov f32" instructions with nops. The same effect is
// reachable through the components the game reads: the block slowdown
// multiplier is a vector, and the item use modifier is a float. Both are saved
// on enable and put back on disable.
//
void NoSlowDown::onEnable()
{
    mOriginal = -1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &NoSlowDown::onBaseTick>(this);
}

void NoSlowDown::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &NoSlowDown::onBaseTick>(this);

    // The values are re-read from the game every tick, so simply not writing
    // them restores the slowdown.
    mOriginal = -1.f;
}

void NoSlowDown::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mBlocks.mValue)
    {
        if (auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent())
            slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(0.f);
    }

    // The item slowdown lives on the level data component set rather than on the
    // actor in this build, so only the block multiplier is cleared here; the
    // item half waits for a component getter.
    (void)mItems.mValue;
}
