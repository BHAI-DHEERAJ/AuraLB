#include "ChestStealer.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/ContainerScreenTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/ContainerManagerModel.hpp>
#include <SDK/Minecraft/Inventory/ContainerScreenController.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/Network/LoopbackPacketSender.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/Packets/InventoryTransactionPacket.hpp>

void ChestStealer::onEnable()
{
    mLastMove = 0;
    mController = nullptr;
    gFeatureManager->mDispatcher->listen<ContainerScreenTickEvent, &ChestStealer::onContainerTick>(this);
}

void ChestStealer::onDisable()
{
    gFeatureManager->mDispatcher->deafen<ContainerScreenTickEvent, &ChestStealer::onContainerTick>(this);
    mController = nullptr;
}

int ChestStealer::findFreeSlot()
{
    auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
    auto* supplies = player ? player->getSupplies() : nullptr;
    auto* container = supplies ? supplies->getContainer() : nullptr;
    if (!container) return -1;

    // only the main inventory (9..35) is filled, the hotbar stays untouched
    for (int i = 9; i < 36; ++i)
    {
        auto* stack = container->getItem(i);
        if (!stack || !stack->getItem()) return i;
    }
    return -1;
}

bool ChestStealer::moveToInventory(int containerSlot, int inventorySlot, ItemStack* stack)
{
    if (!stack) return false;

    static ItemStack blankStack = ItemStack();

    // one action takes the stack out of the container, the second one puts it
    // into the free inventory slot, exactly like a shift click does
    InventoryAction take(containerSlot, stack, &blankStack);
    take.mSource.mType = InventorySourceType::ContainerInventory;
    take.mSource.mContainerId = static_cast<char>(ContainerID::Chest);

    InventoryAction put(inventorySlot, &blankStack, stack);
    put.mSource.mType = InventorySourceType::ContainerInventory;
    put.mSource.mContainerId = static_cast<char>(ContainerID::Inventory);

    auto packet = MinecraftPackets::createPacket<InventoryTransactionPacket>();
    if (!packet) return false;

    auto transaction = std::make_unique<ComplexInventoryTransaction>();
    transaction->data.addAction(take);
    transaction->data.addAction(put);
    packet->mTransaction = std::move(transaction);

    auto* sender = ClientInstance::get() ? ClientInstance::get()->getPacketSender() : nullptr;
    if (!sender) return false;

    sender->sendToServer(packet.get());
    return true;
}

void ChestStealer::onContainerTick(ContainerScreenTickEvent& event)
{
    mController = event.mController;

    auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
    auto* model = player ? player->getContainerManagerModel() : nullptr;
    if (!model) return;

    if (NOW - mLastMove < static_cast<uint64_t>(mDelay.mValue)) return;

    const int slots = static_cast<int>(mSlots.mValue);
    bool containerEmpty = true;

    for (int i = 0; i < slots; ++i)
    {
        auto* stack = model->getSlot(i);
        if (!stack || !stack->getItem()) continue;

        containerEmpty = false;
        const int freeSlot = findFreeSlot();
        if (freeSlot == -1) break;

        mLastMove = NOW;
        moveToInventory(i, freeSlot, stack);
        return;
    }

    if (containerEmpty && mCloseWhenDone.mValue && mController) mController->_tryExit();
}
