#include "Freecam.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/Keyboard.hpp>

void Freecam::onEnable()
{
    mCameraPos = glm::vec3(0.f);
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Freecam::onBaseTick>(this);
}

void Freecam::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Freecam::onBaseTick>(this);
    mCameraPos = glm::vec3(0.f);
}

void Freecam::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    if (mCameraPos == glm::vec3(0.f))
    {
        // start from the head position so the camera does not jump
        mCameraPos = *player->getPos();
        mCameraPos.y += 1.5f;
        if (mNotify.mValue) ChatUtils::displayClientMessage("§7Freecam: §fuse WASD + jump/sneak to fly the camera");
    }

    const float yaw = rotation->mYaw * 3.14159265f / 180.f;
    const float pitch = rotation->mPitch * 3.14159265f / 180.f;
    const float speed = mSpeed.mValue;

    glm::vec3 forward(-std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch));
    glm::vec3 right(std::cos(yaw), 0.f, std::sin(yaw));

    if (Keyboard::mPressedKeys['W']) mCameraPos += forward * speed;
    if (Keyboard::mPressedKeys['S']) mCameraPos -= forward * speed;
    if (Keyboard::mPressedKeys['D']) mCameraPos += right * speed;
    if (Keyboard::mPressedKeys['A']) mCameraPos -= right * speed;
    if (Keyboard::mPressedKeys[VK_SPACE]) mCameraPos.y += speed;
    if (Keyboard::mPressedKeys[VK_SHIFT]) mCameraPos.y -= speed;
}
