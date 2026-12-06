#include "Hitbox.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/AABBShapeComponent.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>

void Hitbox::onEnable()
{
    mOriginal.clear();
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Hitbox::onBaseTick>(this);
}

void Hitbox::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Hitbox::onBaseTick>(this);

    for (auto& [actor, size] : mOriginal)
    {
        if (!actor) continue;
        if (auto* shape = actor->getAABBShapeComponent())
        {
            shape->mWidth = size.first;
            shape->mHeight = size.second;
        }
    }
    mOriginal.clear();
}

void Hitbox::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor || actor == player) continue;
        if (AntiBot::isBot(actor)) continue;
        if (actor->distanceTo(player) > mRange.mValue) continue;

        auto* shape = actor->getAABBShapeComponent();
        if (!shape) continue;

        if (!mOriginal.contains(actor)) mOriginal[actor] = {shape->mWidth, shape->mHeight};
        shape->mWidth = mWidth.mValue;
        shape->mHeight = mHeight.mValue;
    }
}
