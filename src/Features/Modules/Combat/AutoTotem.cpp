//
// AuraLB - AutoTotem module
//
// Automatically keeps a totem of undying in the offhand slot.
//
// The module looks through the inventory for a totem of undying. When it
// finds one and the offhand slot is empty, the totem is moved into the
// offhand with a MobEquipment packet, which is the same way that the game
// itself equips the offhand.
//
// The offhand slot is read from the equipment component of the player, so
// the module knows when the totem was used up and the slot became empty
// again.
//

#include "AutoTotem.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorEquipmentComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/NetworkItemStackDescriptor.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/Network/LoopbackPacketSender.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/Packets/MobEquipmentPacket.hpp>
#include <SDK/Minecraft/Network/Packets/InventoryTransactionPacket.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/StringUtils.hpp>

namespace
{
    // The name of the totem of undying. The name of the item is the id of
    // the item in the data of the game.
    const char* const TotemNames[] = {
        "totem_of_undying",
        "totem",
    };
}

void AutoTotem::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &AutoTotem::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &AutoTotem::onPacketOutEvent>(this);

    mLastHealth = 0.f;
    mDamageTaken = 0.f;
    mLastPlace = 0;
    mAttacking = false;
}

void AutoTotem::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &AutoTotem::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &AutoTotem::onPacketOutEvent>(this);

    mDamageTaken = 0.f;
}

bool AutoTotem::isTotem(ItemStack* stack)
{
    if (!stack) return false;

    Item* item = stack->getItem();
    if (!item) return false;

    const std::string name = StringUtils::toLower(item->mName);
    for (const char* totem : TotemNames)
    {
        if (name == totem) return true;
    }

    return false;
}

int AutoTotem::findTotem()
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return -1;

    auto* supplies = player->getSupplies();
    if (!supplies) return -1;

    auto* container = supplies->getContainer();
    if (!container) return -1;

    // The hotbar is checked first, because the totem that is used first is
    // usually the one that the player has in their hand.
    for (int i = 0; i < 9; i++)
    {
        if (isTotem(container->getItem(i))) return i;
    }

    for (int i = 9; i < 36; i++)
    {
        if (isTotem(container->getItem(i))) return i;
    }

    return -1;
}

bool AutoTotem::equipTotem(int slot)
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return false;

    auto* supplies = player->getSupplies();
    if (!supplies) return false;

    auto* container = supplies->getContainer();
    if (!container) return false;

    ItemStack* stack = container->getItem(slot);
    if (!stack || !isTotem(stack)) return false;

    auto sender = ClientInstance::get()->getPacketSender();
    if (!sender) return false;

    // The packet tells the server that the totem is now in the offhand. The
    // slot of the offhand is 119 and the container is the offhand container.
    auto packet = MinecraftPackets::createPacket<MobEquipmentPacket>();
    packet->mRuntimeId = player->getRuntimeID();
    packet->mItem = NetworkItemStackDescriptor(*stack);
    packet->mSlot = 119;
    packet->mSelectedSlot = supplies->mSelectedSlot;
    packet->mContainerId = MobEquipmentPacket::ContainerID::Offhand;
    packet->mContainerIdByte = static_cast<unsigned char>(MobEquipmentPacket::ContainerID::Offhand);
    packet->mSlotByte = static_cast<unsigned char>(119);
    packet->mSelectedSlotByte = static_cast<unsigned char>(supplies->mSelectedSlot);

    sender->sendToServer(packet.get());

    // The local offhand container is updated as well, so the module knows
    // that the totem is there and does not send the packet over and over.
    if (SimpleContainer* offhand = player->getOffhandContainer())
    {
        offhand->setItem(0, stack);
    }

    if (mAlsoMainHand.mValue)
    {
        // The totem is also put into the main hand, so it can be used right
        // away when the player needs it.
        const int handSlot = supplies->mSelectedSlot;
        if (handSlot != slot)
        {
            container->swapSlots(slot, handSlot);
        }
    }

    if (mShowNotification.mValue)
    {
        ChatUtils::displayClientMessage("§aEquipped a totem in your offhand.");
    }

    mLastPlace = NOW;
    return true;
}

void AutoTotem::onPacketOutEvent(PacketOutEvent& event)
{
    if (mMode.mValue != Mode::OnAttack) return;

    if (event.mPacket->getId() != PacketID::InventoryTransaction) return;

    auto* packet = event.getPacket<InventoryTransactionPacket>();
    if (!packet || !packet->mTransaction) return;

    // An attack is a transaction that is used on another actor.
    if (packet->mTransaction->type != ComplexInventoryTransaction::Type::ItemUseOnEntityTransaction) return;

    const auto* transaction = reinterpret_cast<ItemUseOnActorInventoryTransaction*>(packet->mTransaction.get());
    if (transaction->mActionType != ItemUseOnActorInventoryTransaction::ActionType::Attack) return;

    // The totem is equipped on the next tick, so it is in the offhand before
    // the next attack reaches the server.
    mAttacking = true;
}

void AutoTotem::onBaseTickEvent(BaseTickEvent& event)
{
    auto player = event.mActor;
    if (!player) return;

    const float health = player->getHealth();
    const float absorption = player->getAbsorption();

    // The damage that was taken since the last tick. The absorption is
    // added to the health, because the absorption takes the damage first.
    if (mLastHealth > 0.f)
    {
        const float lost = mLastHealth - (health + absorption);
        if (lost > 0.f) mDamageTaken += lost;
    }
    mLastHealth = health + absorption;

    // The delay between two placements.
    if (mLastPlace != 0 && NOW - mLastPlace < static_cast<uint64_t>(mDelay.mValue)) return;

    // Check whether the module should do anything at all.
    switch (mMode.mValue)
    {
    case Mode::Always:
        break;
    case Mode::LowHealth:
        if (health > static_cast<float>(mHealth.mValue) * 2.f) return;
        break;
    case Mode::OnDamage:
        if (mDamageTaken <= 0.f) return;
        break;
    case Mode::OnAttack:
        // The totem is equipped when the player attacks something, which is
        // handled in the packet event.
        if (!mAttacking) return;
        mAttacking = false;
        break;
    }

    // The offhand slot has to be empty, otherwise there is nothing to do.
    SimpleContainer* offhand = player->getOffhandContainer();
    if (!offhand)
    {
        // Without the offhand container the state of the offhand cannot be
        // read, so nothing is done to avoid sending the packet over and over
        // again.
        return;
    }

    if (ItemStack* offhandStack = offhand->getItem(0))
    {
        if (isTotem(offhandStack)) return;
    }

    const int slot = findTotem();
    if (slot == -1) return;

    equipTotem(slot);

    mDamageTaken = 0.f;
}
