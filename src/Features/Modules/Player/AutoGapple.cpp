#include "AutoGapple.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>

void AutoGapple::onEnable()
{
    mLastEat = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoGapple::onBaseTick>(this);
}

void AutoGapple::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoGapple::onBaseTick>(this);
}

void AutoGapple::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (player->getHealth() > mHealth.mValue) return;
    if (NOW - mLastEat < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* supplies = player->getSupplies();
    auto* container = supplies ? supplies->getContainer() : nullptr;
    if (!container) return;

    // golden apples and enchanted golden apples share the "golden_apple" id
    int slot = -1;
    for (int i = 0; i < 9; ++i)
    {
        auto* stack = container->getItem(i);
        if (!stack || !stack->getItem()) continue;
        if (stack->getItem()->mName.find("golden_apple") != std::string::npos)
        {
            slot = i;
            break;
        }
    }
    if (slot == -1) return;

    mLastEat = NOW;

    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = slot;
    if (auto* gameMode = player->getGameMode()) gameMode->baseUseItem(container->getItem(slot));
    supplies->mSelectedSlot = previous;
}
