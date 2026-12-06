#include "AutoArmor.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>

namespace
{
    bool isArmor(Item* item)
    {
        if (!item) return false;
        const SItemType type = item->getItemType();
        return type == SItemType::Helmet || type == SItemType::Chestplate || type == SItemType::Leggings ||
               type == SItemType::Boots;
    }

    int tierOf(ItemStack* stack)
    {
        if (!stack || !stack->getItem()) return -1;
        return stack->getItem()->getArmorTier();
    }
}

void AutoArmor::onEnable()
{
    mLastEquip = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoArmor::onBaseTick>(this);
}

void AutoArmor::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoArmor::onBaseTick>(this);
}

void AutoArmor::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (NOW - mLastEquip < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* supplies = player->getSupplies();
    auto* container = supplies ? supplies->getContainer() : nullptr;
    auto* armorContainer = player->getArmorContainer();
    if (!container || !armorContainer) return;

    const int limit = mHotbarOnly.mValue ? 9 : 36;
    int bestSlot = -1;
    int bestTier = -1;

    for (int i = 0; i < limit; ++i)
    {
        auto* stack = container->getItem(i);
        if (!isArmor(stack ? stack->getItem() : nullptr)) continue;

        const int armorSlot = stack->getItem()->getArmorSlot();
        const int wornTier = tierOf(armorContainer->getItem(armorSlot));
        const int tier = tierOf(stack);

        // only consider a piece when it is actually an upgrade for its slot
        if (tier <= wornTier) continue;
        if (tier > bestTier)
        {
            bestTier = tier;
            bestSlot = i;
        }
    }

    if (bestSlot < 0) return;

    // equipArmor swaps the stack into the matching armor slot, the replaced
    // piece ends up in the same inventory slot.
    container->equipArmor(bestSlot);
    mLastEquip = NOW;
}
