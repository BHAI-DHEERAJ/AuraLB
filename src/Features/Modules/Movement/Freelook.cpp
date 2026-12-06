#include "Freelook.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/LookInputEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void Freelook::onEnable()
{
    mPendingLook = glm::vec2(0.f);
    gFeatureManager->mDispatcher->listen<LookInputEvent, &Freelook::onLookInput>(this);
}

void Freelook::onDisable()
{
    gFeatureManager->mDispatcher->deafen<LookInputEvent, &Freelook::onLookInput>(this);
    mPendingLook = glm::vec2(0.f);
}

void Freelook::onLookInput(LookInputEvent& event)
{
    // a free look camera is not part of this sdk build, so the look input is
    // scaled instead of being redirected to a second camera
    event.mVec2 *= mSensitivity.mValue;

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    if (auto* rotation = player->getActorRotationComponent())
    {
        rotation->mOldYaw = rotation->mYaw;
        rotation->mOldPitch = rotation->mPitch;
    }
}
