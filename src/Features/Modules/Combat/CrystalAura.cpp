#include "CrystalAura.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/GameMode.hpp>
#include <SDK/Minecraft/Actor/Components/ActorTypeComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/PlayerInventory.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

//
// Horion runs a five step state machine so the slot switch, the place and the
// slot restore each land on a different tick. That is kept: sending all of them
// in one tick is what gets clients flagged.
//
void CrystalAura::onEnable()
{
    mDelay = 0;
    mPreviousSlot = -1;
    mRestoreSlot = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &CrystalAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &CrystalAura::onRender>(this);
}

void CrystalAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &CrystalAura::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &CrystalAura::onRender>(this);

    // put the hotbar back if the module is turned off mid-cycle
    auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
    if (player && mRestoreSlot && mPreviousSlot >= 0)
        if (auto* supplies = player->getSupplies()) supplies->mSelectedSlot = mPreviousSlot;

    mDelay = 0;
    mRestoreSlot = false;
    mHasPreview = false;
}

int CrystalAura::findCrystalSlot(Actor* player)
{
    auto* supplies = player ? player->getSupplies() : nullptr;
    auto* inventory = supplies ? supplies->getContainer() : nullptr;
    if (!inventory) return -1;

    for (int slot = 0; slot < 9; ++slot)
    {
        auto* stack = inventory->getItem(slot);
        if (!stack || !stack->getItem()) continue;
        if (stack->getItem()->mName.find("end_crystal") != std::string::npos) return slot;
    }
    return -1;
}

bool CrystalAura::placeOn(Actor* player, const glm::ivec3& blockPos)
{
    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return false;

    Block* block = blockSource->getBlock(blockPos);
    Block* above = blockSource->getBlock(blockPos + glm::ivec3(0, 1, 0));
    auto* legacy = block ? block->toLegacy() : nullptr;
    auto* legacyAbove = above ? above->toLegacy() : nullptr;
    if (!legacy || !legacyAbove) return false;

    const bool placeable = legacy->mName.find("obsidian") != std::string::npos ||
                           legacy->mName.find("bedrock") != std::string::npos;
    if (!placeable || !legacyAbove->isAir()) return false;

    BlockUtils::placeBlock(glm::vec3(blockPos) + glm::vec3(0.5f, 1.f, 0.5f), BlockUtils::getBlockPlaceFace(blockPos));
    player->swing(ActorSwingSource::Attack);
    return true;
}

void CrystalAura::destroyCrystals(Actor* player)
{
    const float range = mEnhancedDestroy.mValue ? mCrystalRange.mValue : mRange.mValue;

    for (auto* actor : ActorUtils::getActorList(false, false))
    {
        if (!actor || actor == player) continue;

        auto* type = actor->getActorTypeComponent();
        if (!type || type->mType != ActorType::EnderCrystal) continue;

        const float distance = actor->distanceTo(player);
        if (distance > range) continue;

        player->swing(ActorSwingSource::Attack);
        if (auto* gameMode = player->getGameMode()) gameMode->attack(*actor);
        return; // one pop per tick, the way Horion steps through its delay
    }
}

void CrystalAura::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;
    if (++mDelay > 5) mDelay = 0;

    // 0 - nothing, 1 - select the crystal slot, 2 - place, 3 - restore, 4 - pop
    if (mDelay == 1 && mAutoSelect.mValue)
    {
        const int slot = findCrystalSlot(player);
        auto* supplies = player->getSupplies();
        if (slot >= 0 && supplies)
        {
            mPreviousSlot = supplies->mSelectedSlot;
            mRestoreSlot = true;
            if (supplies->mSelectedSlot != slot) supplies->mSelectedSlot = slot;
        }
        return;
    }

    if (mDelay == 2 && mAutoPlace.mValue)
    {
        auto* ci = ClientInstance::get();
        auto* supplies = player->getSupplies();
        if (!ci || !supplies) return;

        auto* inventory = supplies->getContainer();
        auto* held = inventory ? inventory->getItem(supplies->mSelectedSlot) : nullptr;
        if (!held || !held->getItem() || held->getItem()->mName.find("end_crystal") == std::string::npos) return;

        if (mEnhancedPlace.mValue)
        {
            // search the area around every player in range for a placeable block
            for (auto* target : ActorUtils::getActorList(true, true))
            {
                if (!target || target == player) continue;
                if (target->distanceTo(player) > mPlayerRange.mValue) continue;

                const glm::ivec3 targetPos = *target->getPos();
                const int range = static_cast<int>(mPlaceRange.mValue);

                for (int x = -range; x <= range; ++x)
                    for (int z = -range; z <= range; ++z)
                        for (int y = -range; y <= range; ++y)
                        {
                            const glm::ivec3 pos = targetPos + glm::ivec3(x, y, z);
                            mPreviewPos = pos;
                            mHasPreview = true;
                            if (placeOn(player, pos)) return;
                        }
            }
        }
        else
        {
            auto* level = player->getLevel();
            HitResult* hit = level ? level->getHitResult() : nullptr;
            if (!hit || hit->mType != HitType::BLOCK) return;

            mPreviewPos = hit->mBlockPos;
            mHasPreview = true;
            placeOn(player, hit->mBlockPos);
        }
        return;
    }

    if (mDelay == 3 && mRestoreSlot)
    {
        auto* supplies = player->getSupplies();
        if (supplies && mPreviousSlot >= 0) supplies->mSelectedSlot = mPreviousSlot;
        mRestoreSlot = false;
        return;
    }

    if (mDelay == 4) destroyCrystals(player);
}

void CrystalAura::onRender(RenderEvent& event)
{
    if (!mPreview.mValue || !mHasPreview) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const glm::vec3 from = glm::vec3(mPreviewPos) + glm::vec3(0.f, 1.f, 0.f);
    const glm::vec3 to = from + glm::vec3(1.f);

    ImVec2 corners[8]{};
    const glm::vec3 points[8] = {{from.x, from.y, from.z}, {to.x, from.y, from.z}, {to.x, from.y, to.z},
                                 {from.x, from.y, to.z}, {from.x, to.y, from.z}, {to.x, to.y, from.z},
                                 {to.x, to.y, to.z}, {from.x, to.y, to.z}};

    bool visible = false;
    for (int i = 0; i < 8; ++i) visible |= RenderUtils::worldToScreen(points[i], corners[i]);
    if (!visible) return;

    static const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                     {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    for (const auto& edge : edges) dl->AddLine(corners[edge[0]], corners[edge[1]], IM_COL32(190, 64, 128, 255), 1.4f);
}
