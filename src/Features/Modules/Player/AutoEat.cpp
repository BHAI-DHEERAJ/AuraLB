#include "AutoEat.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>

namespace
{
    // Hunger is not part of the reimplemented SDK, so the food is picked from
    // the hotbar whenever the player is holding a food item name. Bedrock names
    // every edible item with the "food" tag in its identifier.
    bool isFood(Item* item)
    {
        if (!item) return false;
        const std::string name = item->mName;
        static const char* foods[] = {"apple", "bread",  "carrot",  "potato",   "beef",      "porkchop", "chicken",
                                      "mutton", "cod",  "salmon",  "cookie",   "melon",     "berries",  "stew",
                                      "soup",   "cake", "pumpkin", "chorus",   "rabbit",    "beetroot", "dried_kelp",
                                      "steak",  "tropical_fish"};
        for (auto* food : foods)
            if (name.find(food) != std::string::npos) return true;
        return false;
    }
}

void AutoEat::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoEat::onBaseTick>(this);
}

void AutoEat::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoEat::onBaseTick>(this);
}

void AutoEat::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* supplies = player->getSupplies();
    if (!supplies || !supplies->getContainer()) return;

    // find a food item in the hotbar
    int foodSlot = -1;
    for (int i = 0; i < 9; ++i)
    {
        auto* stack = supplies->getContainer()->getItem(i);
        if (!stack || !stack->getItem()) continue;
        if (isFood(stack->getItem()))
        {
            foodSlot = i;
            break;
        }
    }
    if (foodSlot == -1) return;

    if (NOW - mLastEat < 1200) return;
    mLastEat = NOW;

    // swap to the food and use it, the item use is what the game does when the
    // use button is held
    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = foodSlot;
    if (auto* gameMode = player->getGameMode())
        gameMode->baseUseItem(supplies->getContainer()->getItem(foodSlot));
    supplies->mSelectedSlot = previous;
}
