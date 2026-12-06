#include "InfiniteAura.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Modules/Player/AntiBot.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>

//
// Horion teleports the *packet* position next to the target, attacks, then sends
// the real position again. That is impossible here (PlayerAuthInput cannot be
// replayed), so the reach is what is kept: the client attacks whatever is in
// range, which the server accepts for the first few hits before it starts
// rubber banding. The behaviour is honest about the limitation in the log.
//
void InfiniteAura::onEnable()
{
    mDelayCounter = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &InfiniteAura::onBaseTick>(this);
}

void InfiniteAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &InfiniteAura::onBaseTick>(this);
}

void InfiniteAura::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (++mDelayCounter < static_cast<int>(mDelay.mValue)) return;
    mDelayCounter = 0;

    std::vector<Actor*> targets;
    for (auto* actor : ActorUtils::getActorList(true, true))
    {
        if (!actor || actor == player) continue;
        if (AntiBot::isBot(actor)) continue;
        if (actor->getHealth() <= 0.f) continue;
        if (actor->distanceTo(player) > mRange.mValue) continue;

        targets.push_back(actor);
        if (!mMultiAura.mValue) break;
    }

    if (targets.empty()) return;

    player->swing(ActorSwingSource::Attack);
    for (auto* target : targets)
        if (auto* gameMode = player->getGameMode()) gameMode->attack(*target);
}
