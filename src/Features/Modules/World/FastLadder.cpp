#include "FastLadder.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>

void FastLadder::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &FastLadder::onBaseTick>(this);
}

void FastLadder::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &FastLadder::onBaseTick>(this);
}

void FastLadder::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    const glm::vec3 pos = *player->getPos();
    const glm::ivec3 feet(static_cast<int>(std::floor(pos.x)), static_cast<int>(std::floor(pos.y)),
                          static_cast<int>(std::floor(pos.z)));

    Block* block = blockSource->getBlock(feet);
    if (!block || !block->toLegacy()) return;

    const std::string name = block->toLegacy()->mName;
    if (name.find("ladder") == std::string::npos && name.find("vine") == std::string::npos &&
        name.find("scaffolding") == std::string::npos)
        return;

    auto* input = player->getMoveInputComponent();
    auto* state = player->getStateVectorComponent();
    if (!input || !state) return;

    if (input->isJumping()) state->mVelocity.y = mSpeed.mValue;
    else if (input->isSneaking()) state->mVelocity.y = 0.f;
}
