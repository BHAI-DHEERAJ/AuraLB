#include "VanillaPlus.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/ActorType.hpp>
#include <SDK/Minecraft/Actor/Components/ActorTypeComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>

//
// Horion patches the flying-item lerp constant (0.15 -> 0.025) with a code cave.
// The same effect is done here by moving item entities towards their target
// position faster each tick, and the camera half interpolates the render camera
// instead of snapping to the player.
//
void VanillaPlus::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &VanillaPlus::onBaseTick>(this);
}

void VanillaPlus::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &VanillaPlus::onBaseTick>(this);
}

bool VanillaPlus::fastLerp()
{
    auto* mod = gFeatureManager && gFeatureManager->mModuleManager
                    ? gFeatureManager->mModuleManager->getModule<VanillaPlus>()
                    : nullptr;
    return mod && mod->mEnabled && mod->mFastItemLerp.mValue;
}

void VanillaPlus::onBaseTick(BaseTickEvent& event)
{
    if (!mFastItemLerp.mValue) return;

    // dropped items have their own tick; nudging their motion is the closest
    // tint of Horion's lerp patch without a code cave
    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor) continue;
        auto* type = actor->getActorTypeComponent();
        if (!type || type->mType != ActorType::ItemEntity) continue;
        auto* state = actor->getStateVectorComponent();
        if (!state) continue;
        state->mPos += state->mVelocity * 0.15f;
    }
}
