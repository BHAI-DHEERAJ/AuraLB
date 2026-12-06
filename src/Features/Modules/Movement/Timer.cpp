#include "Timer.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <Utils/Keyboard.hpp>

void Timer::restore()
{
    if (auto* ci = ClientInstance::get())
        if (auto* sim = ci->getMinecraftSim())
            sim->setSimTimer(20.f);
}

void Timer::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Timer::onBaseTick>(this);
}

void Timer::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Timer::onBaseTick>(this);
    restore();
}

void Timer::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;

    auto* ci = ClientInstance::get();
    auto* sim = ci ? ci->getMinecraftSim() : nullptr;
    if (!sim) return;

    // the sim timer is the number of ticks the game tries to run per second
    if (mOnlyWhileMoving.mValue && !Keyboard::isUsingMoveKeys())
    {
        sim->setSimTimer(20.f);
        return;
    }

    sim->setSimTimer(mSpeed.mValue);
}
