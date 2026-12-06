#include "TimeChanger.hpp"

#include <algorithm>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/World/Level.hpp>

void TimeChanger::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &TimeChanger::onBaseTick>(this);
}

void TimeChanger::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &TimeChanger::onBaseTick>(this);
}

void TimeChanger::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* level = player->getLevel();
    auto* data = level ? level->getLevelData() : nullptr;
    if (!data) return;

    // the tick counter is the only client side clock the sdk exposes, one day is
    // 24000 ticks so the requested hour maps directly onto it. Horion's
    // "modifier" scales how fast that clock runs instead of stopping it.
    const uint64_t ticksPerDay = 24000;
    const uint64_t hour = static_cast<uint64_t>(std::clamp(mTime.mValue, 0.f, 23.9f));
    const uint64_t target = hour * (ticksPerDay / 24);

    if (mFreeze.mValue)
    {
        data->mTick = target;
        return;
    }

    // advance towards the target at the modifier's rate
    const uint64_t step = static_cast<uint64_t>(std::max(1.f, mModifier.mValue * 4.f));
    if (data->mTick < target) data->mTick = std::min(target, data->mTick + step);
    else if (data->mTick > target) data->mTick = std::max(target, data->mTick - step);
}
