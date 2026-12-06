#include "Tower.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <Utils/GameUtils/ItemUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

void Tower::onEnable()
{
    mLastPlace = 0;
    mLastPos = glm::ivec3(INT32_MIN);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Tower::onBaseTick>(this);
}

void Tower::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Tower::onBaseTick>(this);
}

void Tower::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mOnlyJumping.mValue)
    {
        auto* input = player->getMoveInputComponent();
        if (!input || !input->isJumping()) return;
    }

    if (NOW - mLastPlace < static_cast<uint64_t>(mDelay.mValue)) return;

    const glm::vec3 pos = *player->getPos();
    const glm::ivec3 below(static_cast<int>(std::floor(pos.x)), static_cast<int>(std::floor(pos.y)) - 1,
                           static_cast<int>(std::floor(pos.z)));

    if (below == mLastPos) return;
    if (!BlockUtils::isAirBlock(below)) return;

    const int slot = ItemUtils::getBlocks(true);
    if (slot == -1) return;

    auto* supplies = player->getSupplies();
    if (!supplies || !supplies->getContainer()) return;

    const int previous = supplies->mSelectedSlot;
    supplies->mSelectedSlot = slot;
    BlockUtils::placeBlock(glm::vec3(below), -1);
    supplies->mSelectedSlot = previous;

    mLastPlace = NOW;
    mLastPos = below;

    // a small hop keeps the tower going without touching the ground again
    if (auto* state = player->getStateVectorComponent())
        if (player->isOnGround()) state->mVelocity.y = 0.42f;
}
