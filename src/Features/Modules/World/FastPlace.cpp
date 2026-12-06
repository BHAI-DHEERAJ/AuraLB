#include "FastPlace.hpp"

#include <Windows.h>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/GameUtils/ItemUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

void FastPlace::onEnable()
{
    mLastPlace = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &FastPlace::onBaseTick>(this);
}

void FastPlace::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &FastPlace::onBaseTick>(this);
}

void FastPlace::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mOnlyRightClick.mValue && !(GetAsyncKeyState(VK_RBUTTON) & 0x8000)) return;
    if (NOW - mLastPlace < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* level = player->getLevel();
    auto* blockSource = ClientInstance::get() ? ClientInstance::get()->getBlockSource() : nullptr;
    if (!level || !blockSource) return;

    HitResult* hit = level->getHitResult();
    if (!hit || hit->mType != HitType::BLOCK) return;

    // the block is placed against the face the crosshair is pointing at
    const glm::vec3 offset = BlockUtils::blockFaceOffsets[hit->mFacing];
    const glm::ivec3 target(hit->mBlockPos.x + static_cast<int>(offset.x), hit->mBlockPos.y + static_cast<int>(offset.y),
                            hit->mBlockPos.z + static_cast<int>(offset.z));
    if (!BlockUtils::isAirBlock(target)) return;

    const int slot = ItemUtils::getPlaceableItemOnBlock(glm::vec3(hit->mBlockPos), true, true);
    if (slot == -1) return;

    auto* supplies = player->getSupplies();
    if (!supplies || !supplies->getContainer()) return;

    mLastPlace = NOW;

    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = slot;
    BlockUtils::placeBlock(glm::vec3(target), -1);
    supplies->mSelectedSlot = previous;
}
