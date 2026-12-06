#include "Jesus.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Jesus::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Jesus::onBaseTick>(this);
}

void Jesus::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Jesus::onBaseTick>(this);
}

void Jesus::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* ci = ClientInstance::get();
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    auto* state = player->getStateVectorComponent();
    if (!state) return;

    const glm::vec3 pos = *player->getPos();
    const int x = static_cast<int>(std::floor(pos.x));
    const int z = static_cast<int>(std::floor(pos.z));
    const int feetY = static_cast<int>(std::floor(pos.y));

    // only float when the block at the feet is a liquid, air above it is fine
    Block* feet = blockSource->getBlock(glm::ivec3(x, feetY, z));
    if (!feet || !feet->toLegacy()) return;

    const std::string name = feet->toLegacy()->mName;
    if (name.find("water") == std::string::npos && name.find("lava") == std::string::npos) return;

    // holding the player slightly above the surface keeps the game from
    // switching to the swimming state
    state->mVelocity.y = 0.06f;

    if (mOnlyStill.mValue || !Keyboard::isUsingMoveKeys()) return;

    if (auto* rotation = player->getActorRotationComponent())
    {
        const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
        state->mVelocity.x = motion.x;
        state->mVelocity.z = motion.y;
    }
}
