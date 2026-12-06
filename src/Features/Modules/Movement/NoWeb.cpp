#include "NoWeb.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/BlockMovementSlowdownMultiplierComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void NoWeb::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &NoWeb::onBaseTick>(this);
}

void NoWeb::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &NoWeb::onBaseTick>(this);

    if (auto* ci = ClientInstance::get())
        if (auto* player = ci->getLocalPlayer())
            if (auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent())
                slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(1.f);
}

void NoWeb::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    // the slowdown component is what the game uses for webs and berry bushes
    auto* slowdown = player->getBlockMovementSlowdownMultiplierComponent();
    if (slowdown) slowdown->mBlockMovementSlowdownMultiplier = glm::vec3(1.f);

    if (mLegit.mValue) return;

    // check the block the player is standing in to only boost inside a web
    const glm::vec3 pos = *player->getPos();
    Block* block = blockSource->getBlock(glm::ivec3(static_cast<int>(std::floor(pos.x)), static_cast<int>(std::floor(pos.y)),
                                                    static_cast<int>(std::floor(pos.z))));
    if (!block || !block->toLegacy()) return;

    const std::string name = block->toLegacy()->mName;
    if (name.find("web") == std::string::npos && name.find("sweet_berry") == std::string::npos) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!state || !rotation || !Keyboard::isUsingMoveKeys()) return;

    const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
    state->mVelocity.x = motion.x;
    state->mVelocity.z = motion.y;
}
