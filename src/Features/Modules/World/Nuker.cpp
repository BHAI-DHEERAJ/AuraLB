#include "Nuker.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/MiscUtils/BlockUtils.hpp>

void Nuker::onEnable()
{
    mLastBreak = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Nuker::onBaseTick>(this);
}

void Nuker::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Nuker::onBaseTick>(this);
}

void Nuker::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    if (NOW - mLastBreak < static_cast<uint64_t>(mDelay.mValue)) return;

    const glm::ivec3 origin = *player->getPos();
    const int radius = static_cast<int>(mRadius.mValue);
    const int feetY = static_cast<int>(std::floor(player->getPos()->y));

    glm::ivec3 bestPos{};
    bool found = false;
    float bestDist = FLT_MAX;

    for (int x = -radius; x <= radius; ++x)
        for (int y = -radius; y <= radius; ++y)
            for (int z = -radius; z <= radius; ++z)
            {
                const glm::ivec3 pos = origin + glm::ivec3(x, y, z);
                Block* block = blockSource->getBlock(pos);
                if (!block || !block->toLegacy() || block->toLegacy()->isAir()) continue;

                if (mFlatten.mValue && pos.y > feetY) continue;

                if (mOresOnly.mValue)
                {
                    const std::string name = block->toLegacy()->mName;
                    if (name.find("ore") == std::string::npos && name.find("debris") == std::string::npos) continue;
                }

                const float dist = glm::distance(glm::vec3(pos), *player->getPos());
                if (dist < bestDist)
                {
                    bestDist = dist;
                    bestPos = pos;
                    found = true;
                }
            }

    if (!found) return;

    mLastBreak = NOW;
    BlockUtils::destroyBlock(glm::vec3(bestPos), -1);
}
