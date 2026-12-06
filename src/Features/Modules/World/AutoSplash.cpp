#include "AutoSplash.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>

void AutoSplash::onEnable()
{
    mLastThrow = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoSplash::onBaseTick>(this);
}

void AutoSplash::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoSplash::onBaseTick>(this);
}

void AutoSplash::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (player->getHealth() > mHealth.mValue) return;
    if (NOW - mLastThrow < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* supplies = player->getSupplies();
    auto* container = supplies ? supplies->getContainer() : nullptr;
    if (!container) return;

    for (int i = 0; i < 9; ++i)
    {
        auto* stack = container->getItem(i);
        if (!stack || !stack->getItem()) continue;

        const std::string name = stack->getItem()->mName;
        if (name.find("potion") == std::string::npos) continue;
        if (mOnlySplash.mValue && name.find("splash") == std::string::npos) continue;

        mLastThrow = NOW;

        const int previous = supplies->mSelectedSlot;
        supplies->mSelectedSlot = i;
        if (auto* gameMode = player->getGameMode()) gameMode->baseUseItem(stack);
        supplies->mSelectedSlot = previous;
        return;
    }
}
