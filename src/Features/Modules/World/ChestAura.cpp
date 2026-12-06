#include "ChestAura.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

void ChestAura::onEnable()
{
    mLastScan = 0;
    mLastCount = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &ChestAura::onBaseTick>(this);
}

void ChestAura::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &ChestAura::onBaseTick>(this);
    mLastCount = 0;
}

void ChestAura::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;
    if (NOW - mLastScan < static_cast<uint64_t>(mDelay.mValue)) return;
    mLastScan = NOW;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    const glm::ivec3 origin = *player->getPos();
    const int radius = static_cast<int>(mRange.mValue);
    int count = 0;

    for (int x = -radius; x <= radius; ++x)
        for (int y = -radius; y <= radius; ++y)
            for (int z = -radius; z <= radius; ++z)
            {
                Block* block = blockSource->getBlock(origin + glm::ivec3(x, y, z));
                if (!block || !block->toLegacy() || block->toLegacy()->isAir()) continue;

                const std::string name = block->toLegacy()->mName;
                if (name.find("chest") == std::string::npos && name.find("barrel") == std::string::npos &&
                    name.find("shulker") == std::string::npos)
                    continue;

                if (!mThroughWalls.mValue && !player->canSee(player)) continue;

                ++count;
            }

    if (count != mLastCount && mNotify.mValue && count > 0)
        ChatUtils::displayClientMessage("§7ChestAura: §f{} container(s) in range", count);

    mLastCount = count;
}
