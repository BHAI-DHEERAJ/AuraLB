#include "AutoTool.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/GameUtils/ItemUtils.hpp>

void AutoTool::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoTool::onBaseTick>(this);
}

void AutoTool::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoTool::onBaseTick>(this);
}

void AutoTool::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mHold.mValue && !player->isDestroying()) return;

    auto* level = player->getLevel();
    auto* blockSource = ClientInstance::get() ? ClientInstance::get()->getBlockSource() : nullptr;
    if (!level || !blockSource) return;

    HitResult* hit = level->getHitResult();
    if (!hit || hit->mType != HitType::BLOCK) return;

    Block* block = blockSource->getBlock(hit->mBlockPos);
    if (!block) return;

    const int slot = ItemUtils::getBestBreakingTool(block, true);
    if (slot == -1) return;

    auto* supplies = player->getSupplies();
    if (!supplies || supplies->mSelectedSlot == slot) return;

    supplies->mSelectedSlot = slot;
}
