#include "Step.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MaxAutoStepComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void Step::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Step::onBaseTick>(this);
}

void Step::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Step::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (auto* step = player->getMaxAutoStepComponent())
                step->mMaxStepHeight = 0.6f;
}

void Step::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;
    if (mOnlyOnGround.mValue && !player->isOnGround()) return;

    if (auto* step = player->getMaxAutoStepComponent()) step->mMaxStepHeight = mHeight.mValue;
}
