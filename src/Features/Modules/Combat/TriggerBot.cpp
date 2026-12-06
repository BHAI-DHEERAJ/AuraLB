#include "TriggerBot.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <SDK/Minecraft/Actor/EntityContext.hpp>

void TriggerBot::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &TriggerBot::onBaseTick>(this);
}

void TriggerBot::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &TriggerBot::onBaseTick>(this);
}

void TriggerBot::onBaseTick(BaseTickEvent& event)
{
    Actor* player = event.mActor;
    if (!player) return;

    if (mWeaponsOnly.mValue)
    {
        auto* supplies = player->getSupplies();
        if (!supplies) return;
        auto* item = supplies->getContainer() ? supplies->getContainer()->getItem(supplies->mSelectedSlot) : nullptr;
        if (!item || !item->getItem() || !item->getItem()->isSword()) return;
    }

    auto* level = player->getLevel();
    if (!level) return;
    HitResult* hit = level->getHitResult();
    if (!hit || hit->mType != HitType::ENTITY) return;

    const float aps = mAPS.mValue > 0.f ? mAPS.mValue : 12.f;
    if (NOW - mLastAttack < static_cast<uint64_t>(1000.f / aps)) return;

    // The hit result carries the weak entity reference, so find the actor with
    // the same entity id in the actor list.
    Actor* target = nullptr;
    for (auto* actor : ActorUtils::getActorList(false, true))
    {
        if (actor && actor->mContext.mEntityId == hit->mEntity.id)
        {
            target = actor;
            break;
        }
    }
    if (!target || target == player || target->getHealth() <= 0.f) return;
    if (target->distanceTo(player) > mRange.mValue) return;

    mLastAttack = NOW;
    if (mSwing.mValue) player->swing(ActorSwingSource::Attack);
    if (auto* gameMode = player->getGameMode()) gameMode->attack(*target);
}
