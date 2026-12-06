#include "Twerk.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void Twerk::onEnable()
{
    mLastToggle = 0;
    mSneaking = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Twerk::onBaseTick>(this);
}

void Twerk::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Twerk::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (auto* input = player->getMoveInputComponent())
                input->setSneaking(false);

    mSneaking = false;
}

void Twerk::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // Horion: delay * 20 ticks, which is the same as the seconds setting here
    if (NOW - mLastToggle < static_cast<uint64_t>(mDelay.mValue * 1000.f)) return;
    mLastToggle = NOW;

    mSneaking = !mSneaking;
    if (auto* input = player->getMoveInputComponent()) input->setSneaking(mSneaking);
}
