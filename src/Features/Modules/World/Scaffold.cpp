#include "Scaffold.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/GameUtils/ItemUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void Scaffold::onEnable()
{
    mLastPos = glm::ivec3(INT32_MIN);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Scaffold::onBaseTick>(this);
}

void Scaffold::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Scaffold::onBaseTick>(this);
}

void Scaffold::place()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    const glm::vec3 pos = *player->getPos();
    const glm::ivec3 below(static_cast<int>(std::floor(pos.x)), static_cast<int>(std::floor(pos.y)) - 1,
                           static_cast<int>(std::floor(pos.z)));

    if (below == mLastPos) return;
    if (!BlockUtils::isAirBlock(below)) return;

    // pick a block from the hotbar
    const int slot = ItemUtils::getBlocks(true);
    if (slot == -1) return;

    auto* supplies = player->getSupplies();
    if (!supplies || !supplies->getContainer()) return;

    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = slot;
    BlockUtils::placeBlock(glm::vec3(below), -1);
    supplies->mSelectedSlot = previous;

    mLastPos = below;
}

void Scaffold::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    // tower mode keeps the player in the air so the block below can be replaced
    if (mTower.mValue)
    {
        if (auto* input = player->getMoveInputComponent())
        {
            if (input->isJumping())
                if (auto* state = player->getStateVectorComponent())
                {
                    state->mVelocity.y = 0.4f;
                }
        }
    }

    if (mSneak.mValue)
        player->setStatusFlag(ActorFlags::Sneaking, true);

    if (NOW - mLastPlace < static_cast<uint64_t>(mDelay.mValue)) return;
    mLastPlace = NOW;
    place();
}
