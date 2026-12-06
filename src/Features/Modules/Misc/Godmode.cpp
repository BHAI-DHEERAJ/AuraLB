#include "Godmode.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/AttributesComponent.hpp>

#include <algorithm>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>

//
// Horion calls causeFallDamage with a negative-ish value every few ticks, which
// the game turns into healing, and forces onGround in the movement packet.
//
// causeFallDamage is not exposed by this sdk, so the healing half is done by
// writing the health attribute directly: the client already owns its health value
// locally, and pushing it back up each tick is the same net effect for the player.
// The movement packet half is the original one and is kept as it is.
//
void Godmode::onEnable()
{
    mDelay = 0;
    mSavedHealth = -1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Godmode::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &Godmode::onPacketOut>(this);
}

void Godmode::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Godmode::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &Godmode::onPacketOut>(this);
    mDelay = 0;
    mSavedHealth = -1.f;
}

void Godmode::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (++mDelay < static_cast<int>(mRegenDelay.mValue)) return;
    mDelay = 0;

    auto* attributes = player->getAttributesComponent();
    if (!attributes) return;

    // The health attribute is the game's own store, so raising its current value
    // is what causeFallDamage does on Horion's build, without the fall damage.
    auto* health = attributes->mBaseAttributeMap.getInstance(AttributeId::Health);
    if (!health) return;

    const float current = health->mCurrentValue;
    if (current <= 0.f) return;

    health->mCurrentValue = std::min(health->mCurrentMaxValue, current + mRegenValue.mValue);
}

void Godmode::onPacketOut(PacketOutEvent& event)
{
    if (auto* move = event.getPacket<MovePlayerPacket>()) move->mOnGround = true;
}
