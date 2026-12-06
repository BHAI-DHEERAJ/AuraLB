#include "InventoryCleaner.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>

//
// The junk list is the same idea Horion uses: blocks and materials you never
// want to keep after a fight. Anything else is left alone, and the tools/food
// switches protect the items you actually need.
//
bool InventoryCleaner::isJunk(const std::string& name, const Item* item)
{
    static const char* junk[] = {"dirt",   "grass_block", "gravel",     "sand",       "cobblestone", "netherrack",
                                 "andesite", "diorite",   "granite",    "tuff",       "deepslate",   "stone",
                                 "seeds",   "wheat_seeds", "beetroot_seeds", "pumpkin_seeds", "melon_seeds",
                                 "rotten_flesh", "poisonous_potato", "spider_eye", "bone", "string", "feather",
                                 "flint",   "leather",   "egg",        "sugar_cane", "wheat",       "stick"};

    for (const char* entry : junk)
        if (name.find(entry) != std::string::npos) return true;

    return false;
}

void InventoryCleaner::onEnable()
{
    mLastDrop = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &InventoryCleaner::onBaseTick>(this);
}

void InventoryCleaner::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &InventoryCleaner::onBaseTick>(this);
}

void InventoryCleaner::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;
    if (NOW - mLastDrop < mDelay.mValue) return;

    auto* ci = ClientInstance::get();
    auto* supplies = player->getSupplies();
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (!ci || !inventory) return;

    // only the main inventory is cleaned, the hotbar is left as it is
    for (int slot = 9; slot < 36; ++slot)
    {
        auto* stack = inventory->getItem(slot);
        if (!stack) continue;

        auto* item = stack->getItem();
        if (!item) continue;

        const std::string name = item->mName;
        if (name.empty()) continue;

        if (mKeepTools.mValue &&
            (name.find("sword") != std::string::npos || name.find("pickaxe") != std::string::npos ||
             name.find("axe") != std::string::npos || name.find("shovel") != std::string::npos ||
             name.find("helmet") != std::string::npos || name.find("chestplate") != std::string::npos ||
             name.find("leggings") != std::string::npos || name.find("boots") != std::string::npos ||
             name.find("shield") != std::string::npos || name.find("totem") != std::string::npos))
            continue;

        if (mKeepFood.mValue &&
            (name.find("apple") != std::string::npos || name.find("bread") != std::string::npos ||
             name.find("golden_carrot") != std::string::npos || name.find("steak") != std::string::npos ||
             name.find("porkchop") != std::string::npos || name.find("chicken") != std::string::npos ||
             name.find("mutton") != std::string::npos))
            continue;

        if (!mDropJunk.mValue || !isJunk(name, item)) continue;

        inventory->dropSlot(slot);
        mLastDrop = NOW;
        return; // one drop per delay keeps the packet rate sane
    }
}
