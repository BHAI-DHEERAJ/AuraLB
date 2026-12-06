#include "InstantPlace.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <Utils/GameUtils/ItemUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

void InstantPlace::onEnable()
{
    mLastPlace = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &InstantPlace::onBaseTick>(this);
}

void InstantPlace::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &InstantPlace::onBaseTick>(this);
}

void InstantPlace::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mWhileJumping.mValue && player->isOnGround()) return;
    if (NOW - mLastPlace < static_cast<uint64_t>(mDelay.mValue)) return;

    const glm::vec3 pos = *player->getPos();
    const glm::ivec3 below(static_cast<int>(std::floor(pos.x)), static_cast<int>(std::floor(pos.y)) - 1,
                           static_cast<int>(std::floor(pos.z)));

    if (!BlockUtils::isAirBlock(below)) return;

    const int slot = ItemUtils::getBlocks(true);
    if (slot == -1) return;

    auto* supplies = player->getSupplies();
    if (!supplies || !supplies->getContainer()) return;

    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = slot;
    BlockUtils::placeBlock(glm::vec3(below), -1);
    supplies->mSelectedSlot = previous;

    mLastPlace = NOW;
}
