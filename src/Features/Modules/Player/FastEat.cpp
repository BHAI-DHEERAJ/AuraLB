#include "FastEat.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/ActorFlags.hpp>
#include <SDK/Minecraft/Actor/Components/BlockMovementSlowdownMultiplierComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void FastEat::applySlowdown(Actor* player, float value)
{
    if (!player) return;
    if (auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent())
        slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(value);
}

void FastEat::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &FastEat::onBaseTick>(this);
}

void FastEat::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &FastEat::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        applySlowdown(ci->getLocalPlayer(), 1.f);
}

void FastEat::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (!player->getStatusFlag(ActorFlags::Usingitem)) return;

    // the eating slowdown is also what makes the animation feel slow, scaling
    // it down below one makes the whole use action finish faster on the client
    applySlowdown(player, 1.f / mMultiplier.mValue);
}
