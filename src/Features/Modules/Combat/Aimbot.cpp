#include "Aimbot.hpp"

#include <Windows.h>

#include <cfloat>

#include <algorithm>
#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

void Aimbot::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Aimbot::onBaseTick>(this);
}

void Aimbot::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Aimbot::onBaseTick>(this);
}

float Aimbot::wrapAngle(float angle)
{
    // keeps every angle difference inside [-180, 180] so the rotation always
    // takes the shortest way around
    return static_cast<float>(std::remainder(angle, 360.0));
}

Actor* Aimbot::findTarget(Actor* localPlayer)
{
    if (!localPlayer) return nullptr;

    auto* rotation = localPlayer->getActorRotationComponent();
    if (!rotation) return nullptr;

    Actor* best = nullptr;
    float bestDistance = FLT_MAX;

    for (auto* actor : ActorUtils::getActorList(mPlayersOnly.mValue, true))
    {
        if (!actor || actor == localPlayer || !actor->isValid()) continue;
        if (actor->getHealth() <= 0.f) continue;

        const float distance = actor->distanceTo(localPlayer);
        if (distance > mRange.mValue) continue;

        const glm::vec2 rots = MathUtils::getRots(*localPlayer->getPos(), actor->getAABB());
        if (std::fabs(wrapAngle(rots.y - rotation->mYaw)) > mFov.mValue * 0.5f) continue;

        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = actor;
        }
    }

    return best;
}

void Aimbot::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (mHoldAttack.mValue && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    Actor* target = findTarget(player);
    if (!target) return;

    const glm::vec2 rots = MathUtils::getRots(*player->getPos(), target->getAABB());
    const float step = mSpeed.mValue;

    const float yawDelta = std::clamp(wrapAngle(rots.y - rotation->mYaw), -step, step);
    const float pitchDelta = std::clamp(rots.x - rotation->mPitch, -step, step);

    rotation->mYaw += yawDelta;
    rotation->mPitch = std::clamp(rotation->mPitch + pitchDelta, -89.f, 89.f);
    rotation->mOldYaw = rotation->mYaw;
    rotation->mOldPitch = rotation->mPitch;
}
