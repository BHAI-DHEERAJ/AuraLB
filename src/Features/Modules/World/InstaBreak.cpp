#include "InstaBreak.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/HitResult.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

void InstaBreak::onEnable()
{
    mLastBreak = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &InstaBreak::onBaseTick>(this);
}

void InstaBreak::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &InstaBreak::onBaseTick>(this);
}

void InstaBreak::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (NOW - mLastBreak < static_cast<uint64_t>(mDelay.mValue)) return;

    auto* level = player->getLevel();
    auto* blockSource = ClientInstance::get() ? ClientInstance::get()->getBlockSource() : nullptr;
    if (!level || !blockSource) return;

    HitResult* hit = level->getHitResult();
    if (!hit || hit->mType != HitType::BLOCK) return;

    const glm::ivec3 pos = hit->mBlockPos;

    if (mFlatten.mValue && pos.y > static_cast<int>(std::floor(player->getPos()->y))) return;

    Block* block = blockSource->getBlock(pos);
    if (!block || !block->toLegacy() || block->toLegacy()->isAir()) return;

    const std::string name = block->toLegacy()->mName;
    if (mIgnoreBedrock.mValue && name.find("bedrock") != std::string::npos) return;

    mLastBreak = NOW;
    BlockUtils::destroyBlock(glm::vec3(pos), -1, true);
}
