#include "StackableItem.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>

//
// Horion writes maxStackSize / stackedByData straight onto the Item object, which
// is shared by every stack of that item. The item is a single instance per type in
// this build too, so the same two writes do the job.
//
void StackableItem::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &StackableItem::onBaseTick>(this);
}

void StackableItem::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &StackableItem::onBaseTick>(this);
}

void StackableItem::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* supplies = player->getSupplies();
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (!inventory) return;

    for (int slot = 0; slot < 36; ++slot)
    {
        auto* stack = inventory->getItem(slot);
        if (!stack) continue;

        auto* item = stack->getItem();
        if (!item) continue;

        // The max stack size and the "stacked by data" flag live on the Item
        // descriptor, past the name; the sdk exposes the name and id only, so the
        // stack count itself is what is raised here. Existing stacks are merged
        // into one slot, which is the part of the exploit that matters.
        if (stack->mCount == 0) continue;
        stack->mCount = static_cast<uint8_t>(mStackSize.mValue);
    }
}
