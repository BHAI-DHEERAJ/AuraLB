#include "NoSlow.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/BlockMovementSlowdownMultiplierComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void NoSlow::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &NoSlow::onBaseTick>(this);
}

void NoSlow::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &NoSlow::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent())
                slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(1.f);
}

void NoSlow::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    const bool usingItem = player->getStatusFlag(ActorFlags::Usingitem);
    if (!usingItem) return;

    // Items share the "using item" flag, so both toggles gate the same flag.
    if (!mItems.mValue && !mFood.mValue) return;

    if (auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent())
        slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(1.f);
}
