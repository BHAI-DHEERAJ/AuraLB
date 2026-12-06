#include "Teleport.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>

void Teleport::onEnable()
{
    mLastTeleport = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Teleport::onBaseTick>(this);
}

void Teleport::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Teleport::onBaseTick>(this);
}

void Teleport::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    if (NOW - mLastTeleport < static_cast<uint64_t>(mCooldown.mValue)) return;

    auto* ci = ClientInstance::get();
    if (!ci || ci->getScreenName() == "chat_screen") return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    // move along the direction the camera is facing, ignoring the pitch so the
    // teleport always lands on the same height band
    const float yaw = rotation->mYaw * 3.14159265f / 180.f;
    const float distance = mDistance.mValue;

    const glm::vec3 pos = *player->getPos();
    const glm::vec3 target(pos.x - std::sin(yaw) * distance, pos.y, pos.z + std::cos(yaw) * distance);

    mLastTeleport = NOW;
    player->setPosition(target);
}
