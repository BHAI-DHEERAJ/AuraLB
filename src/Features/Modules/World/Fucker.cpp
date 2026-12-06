#include "Fucker.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>

//
// Horion matches on the legacy numeric block ids; the sdk works with names, so
// the same list is expressed as names. One block per tick, closest first, the way
// Horion returns after the first hit.
//
void Fucker::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Fucker::onBaseTick>(this);
}

void Fucker::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Fucker::onBaseTick>(this);
}

void Fucker::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    const int range = static_cast<int>(mRange.mValue);
    const glm::ivec3 origin = *player->getPos();

    glm::ivec3 bestPos{};
    bool found = false;
    bool isCake = false;
    float bestDist = FLT_MAX;

    for (int x = -range; x <= range; ++x)
        for (int z = -range; z <= range; ++z)
            for (int y = -range; y <= range; ++y)
            {
                const glm::ivec3 pos = origin + glm::ivec3(x, y, z);
                Block* block = blockSource->getBlock(pos);
                auto* legacy = block ? block->toLegacy() : nullptr;
                if (!legacy || legacy->isAir()) continue;

                const std::string& name = legacy->mName;
                bool destroy = false;
                bool eat = false;

                if (mBeds.mValue && name.find("bed") != std::string::npos) destroy = true;
                if (mEggs.mValue && name.find("dragon_egg") != std::string::npos) destroy = true;
                if (mCakes.mValue && name.find("cake") != std::string::npos) eat = true;
                if (mChests.mValue && name.find("chest") != std::string::npos) destroy = true;
                if (mBarrels.mValue && name.find("barrel") != std::string::npos) destroy = true;
                if (!destroy && !eat) continue;

                const float dist = glm::distance(glm::vec3(pos), *player->getPos());
                if (dist < bestDist)
                {
                    bestDist = dist;
                    bestPos = pos;
                    isCake = eat;
                    found = true;
                }
            }

    if (found)
    {
        player->swing(ActorSwingSource::Attack);
        if (isCake) BlockUtils::placeBlock(glm::vec3(bestPos), -1);
        else BlockUtils::destroyBlock(glm::vec3(bestPos), -1);
    }

    if (!mTreasures.mValue) return;

    // Horion also attacks the "Treasure" entities next to you
    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor || actor == player) continue;
        if (actor->getNameTag().find("Treasure") == std::string::npos) continue;
        if (actor->distanceTo(player) > 5.f) continue;

        player->swing(ActorSwingSource::Attack);
        if (auto* gameMode = player->getGameMode()) gameMode->attack(*actor);
        break;
    }
}
