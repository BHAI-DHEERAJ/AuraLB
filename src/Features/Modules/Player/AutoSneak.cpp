#include "AutoSneak.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/ActorFlags.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/Keyboard.hpp>

void AutoSneak::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoSneak::onBaseTick>(this);
}

void AutoSneak::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoSneak::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (auto* input = player->getMoveInputComponent())
                input->setSneaking(false);
}

void AutoSneak::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mOnlyWhileStill.mValue && Keyboard::isUsingMoveKeys()) return;
    if (mWhileUsing.mValue && !player->getStatusFlag(ActorFlags::Usingitem)) return;

    // the move input is what the game reads before it sends the sneak flag
    if (auto* input = player->getMoveInputComponent()) input->setSneaking(true);

    if (!player->getStatusFlag(ActorFlags::Sneaking)) player->setStatusFlag(ActorFlags::Sneaking, true);
}
