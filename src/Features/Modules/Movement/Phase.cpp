#include "Phase.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/MoveInputComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Phase::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Phase::onBaseTick>(this);
}

void Phase::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Phase::onBaseTick>(this);
}

void Phase::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!state || !rotation) return;

    // the collision is resolved by the client movement code, so the position is
    // advanced by hand instead of through the velocity
    const glm::vec3 pos = *player->getPos();
    glm::vec3 target = pos;

    if (Keyboard::isUsingMoveKeys())
    {
        const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue);
        target.x += motion.x;
        target.z += motion.y;
    }

    if (mVertical.mValue)
    {
        if (auto* input = player->getMoveInputComponent())
        {
            if (input->isJumping()) target.y += mSpeed.mValue;
            else if (input->isSneaking()) target.y -= mSpeed.mValue;
        }
    }

    if (target == pos) return;

    state->mVelocity = glm::vec3(0.f);
    player->setPosition(target);
}
