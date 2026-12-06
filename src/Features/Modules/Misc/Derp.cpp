#include "Derp.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>

void Derp::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Derp::onBaseTick>(this);
}

void Derp::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Derp::onBaseTick>(this);
}

void Derp::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    rotation->mOldYaw = rotation->mYaw;
    rotation->mOldPitch = rotation->mPitch;

    rotation->mYaw += mSpeed.mValue;
    if (rotation->mYaw > 180.f) rotation->mYaw -= 360.f;

    if (mPitch.mValue)
    {
        rotation->mPitch += mSpeed.mValue * 0.5f;
        if (rotation->mPitch > 89.f) rotation->mPitch = -89.f;
    }
}
