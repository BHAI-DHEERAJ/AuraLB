#include "Speed.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Speed::onEnable()
{
    mCurrentFriction = 1.f;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Speed::onBaseTick>(this);
}

void Speed::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Speed::onBaseTick>(this);
    if (mTimer.mValue)
        if (auto* ci = ClientInstance::get())
            if (auto* sim = ci->getMinecraftSim())
                sim->setSimTimer(20.f);
}

void Speed::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* state = player->getStateVectorComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!state || !rotation) return;

    if (mOnlyOnGround.mValue && !player->isOnGround()) return;

    switch (mMode.mValue)
    {
    case Mode::Friction:
    {
        if (player->isOnGround()) mCurrentFriction = 1.f;
        else mCurrentFriction *= mFriction.mValue;

        if (Keyboard::isUsingMoveKeys())
        {
            const glm::vec2 motion = MathUtils::getMotion(rotation->mYaw, mSpeed.mValue * mCurrentFriction);
            state->mVelocity.x = motion.x;
            state->mVelocity.z = motion.y;
        }
        break;
    }
    case Mode::Strafe:
    {
        if (!Keyboard::isUsingMoveKeys()) break;
        // push the player along the direction they are already moving in
        glm::vec2 dir(state->mVelocity.x, state->mVelocity.z);
        const float length = glm::length(dir);
        if (length < 0.01f) dir = glm::vec2(std::cos(glm::radians(rotation->mYaw)),
                                            std::sin(glm::radians(rotation->mYaw)));
        else dir /= length;

        const float target = mSpeed.mValue;
        state->mVelocity.x = dir.x * target;
        state->mVelocity.z = dir.y * target;
        break;
    }
    case Mode::Timer:
        break;
    }

    if (mTimer.mValue)
        if (auto* sim = ClientInstance::get()->getMinecraftSim())
            sim->setSimTimer(mTimerSpeed.mValue);
}
