#include "AntiBot.hpp"

#include <Features/FeatureManager.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorTypeComponent.hpp>
#include <SDK/Minecraft/Actor/Components/AABBShapeComponent.hpp>
#include <SDK/Minecraft/Actor/ActorFlags.hpp>
#include <SDK/Minecraft/Actor/Components/ActorDataFlagComponent.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Components/ActorUniqueIDComponent.hpp>

#include <cmath>
#include <unordered_map>

#include <Utils/GameUtils/ActorUtils.hpp>
#include <unordered_set>

//
// The checks are the ones Horion lists; the module itself only exists to be the
// switch, the filtering happens where targets are picked. To keep that simple a
// global bot list is filled here and the combat and esp modules ask
// AntiBot::isBot() before they act on an entity.
//
namespace
{
    std::unordered_set<Actor*> gBots;
}

bool AntiBot::isBot(Actor* actor)
{
    if (!actor) return false;
    auto* mod = gFeatureManager && gFeatureManager->mModuleManager
                    ? gFeatureManager->mModuleManager->getModule<AntiBot>()
                    : nullptr;
    if (!mod || !mod->mEnabled) return false;

    if (mod->mOtherCheck.mValue && actor->getHealth() <= 0.f) return true;

    if (mod->mInvisibleCheck.mValue)
    {
        if (auto* flags = actor->getActorDataFlagComponent())
            if (flags->getStatusFlag(ActorFlags::Invisible)) return true;
    }

    if (mod->mEntityIdCheck.mValue)
    {
        if (auto* id = actor->getActorUniqueIDComponent())
            if (id->mUniqueID == 0) return true;
    }

    if (mod->mHitboxCheck.mValue)
    {
        // a real player is 1.8 tall and 0.6 wide
        if (auto* shape = actor->getAABBShapeComponent())
        {
            const bool vanilla = std::fabs(shape->mHeight - 1.8f) < 0.2f && std::fabs(shape->mWidth - 0.6f) < 0.2f;
            if (!vanilla) return true;
        }
    }

    if (mod->mExtraCheck.mValue)
        return gBots.contains(actor);

    return false;
}

void AntiBot::onEnable()
{
    gBots.clear();
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AntiBot::onBaseTick>(this);
}

void AntiBot::onDisable() { gBots.clear(); }

//
// The "extra" check needs a history: a real player keeps moving, so the entities
// whose position has not changed for a couple of seconds are remembered here.
//
namespace
{
    struct Tracked
    {
        glm::vec3 mPos;
        uint64_t mSince;
    };
    std::unordered_map<Actor*, Tracked> gTracked;
      constexpr uint64_t kStillMs = 2000;
}

void AntiBot::onBaseTick(BaseTickEvent& event)
{
    if (!mExtraCheck.mValue)
    {
        gBots.clear();
        return;
    }

    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor || actor == event.mActor) continue;

        const glm::vec3 pos = *actor->getPos();
        auto& tracked = gTracked[actor];
        if (tracked.mSince == 0 || glm::distance(tracked.mPos, pos) > 0.05f)
        {
            tracked.mPos = pos;
            tracked.mSince = NOW;
            gBots.erase(actor);
        }
        else if (NOW - tracked.mSince > kStillMs)
        {
            gBots.insert(actor);
        }
    }
}
