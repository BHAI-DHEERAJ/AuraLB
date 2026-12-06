#include "AutoTotem.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>

#include <string>

void AutoTotem::onEnable()
{
    mLastSwap = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoTotem::onBaseTick>(this);
}

void AutoTotem::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoTotem::onBaseTick>(this);
}

void AutoTotem::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (!mAlways.mValue && player->getHealth() > mHealth.mValue) return;
    if (NOW - mLastSwap < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* supplies = player->getSupplies();
    auto* container = supplies ? supplies->getContainer() : nullptr;
    auto* offhand = player->getOffhandContainer();
    if (!container || !offhand) return;

    auto* held = offhand->getItem(0);
    if (held && held->getItem() && held->getItem()->mName.find("totem") != std::string::npos) return;

    // find a totem anywhere in the inventory and swap it into the offhand
    for (int i = 0; i < 36; ++i)
    {
        auto* stack = container->getItem(i);
        if (!stack || !stack->getItem()) continue;
        if (stack->getItem()->mName.find("totem") == std::string::npos) continue;

        container->swapSlots(i, supplies->mInHandSlot);
        mLastSwap = NOW;
        return;
    }
}
