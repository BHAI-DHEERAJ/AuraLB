#include "ChestAura.hpp"

#include <algorithm>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>

//
// Horion walks the cube around the player, and uses (buildBlock on) the first
// chest it has not opened yet, then returns for that tick. The inventory-full
// guard is Horion's too: opening a chest with no room is pointless.
//
void ChestAura::onEnable()
{
    mOpened.clear();
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &ChestAura::onBaseTick>(this);
}

void ChestAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &ChestAura::onBaseTick>(this);
    mOpened.clear();
}

void ChestAura::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    // only while the hud has the input, like Horion's canUseMoveKeys check
    if (ci->getScreenName() != "hud_screen") return;

    // a full inventory means there is nothing to gain
    auto* supplies = player->getSupplies();
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (inventory)
    {
        bool room = false;
        for (int slot = 9; slot < 36; ++slot)
        {
            auto* stack = inventory->getItem(slot);
            if (!stack || !stack->getItem()) { room = true; break; }
        }
        if (!room) return;
    }

    const glm::ivec3 origin = *player->getPos();
    const int range = static_cast<int>(mRange.mValue);

    for (int x = -range; x <= range; ++x)
        for (int z = -range; z <= range; ++z)
            for (int y = -range; y <= range; ++y)
            {
                const glm::ivec3 pos = origin + glm::ivec3(x, y, z);
                Block* block = blockSource->getBlock(pos);
                auto* legacy = block ? block->toLegacy() : nullptr;
                if (!legacy || legacy->isAir()) continue;

                const std::string& name = legacy->mName;
                bool open = name.find("chest") != std::string::npos && name.find("ender") == std::string::npos;
                if (mEnderChests.mValue && name.find("ender_chest") != std::string::npos) open = true;
                if (!open) continue;

                if (std::find(mOpened.begin(), mOpened.end(), pos) != mOpened.end()) continue;

                if (auto* gameMode = player->getGameMode())
                {
                    gameMode->buildBlock(pos, 1, 0, false);
                    mOpened.push_back(pos);
                }
                return; // one container per tick
            }
}
