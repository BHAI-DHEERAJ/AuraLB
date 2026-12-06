#include "Sprint.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <Utils/Keyboard.hpp>

void Sprint::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Sprint::onBaseTick>(this);
}

void Sprint::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Sprint::onBaseTick>(this);
}

void Sprint::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mOnlyMoving.mValue && !Keyboard::isUsingMoveKeys()) return;

    if (auto* input = player->getMoveInputComponent()) input->setSprinting(true);
}
