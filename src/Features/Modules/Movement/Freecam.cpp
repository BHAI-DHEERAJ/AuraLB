#include "Freecam.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/CameraComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/Keyboard.hpp>

//
// Freecam moves the camera component of the local player, which is what the
// renderer reads for the view matrix. The body keeps its position, so the world
// is rendered from wherever the camera was flown to and the player does not
// move. That also means the game does not need a second camera entity.
//
void Freecam::onEnable()
{
    mCameraPos = glm::vec3(0.f);
    mBodyPos = glm::vec3(0.f);
    mStarted = false;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Freecam::onBaseTick>(this);
}

void Freecam::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Freecam::onBaseTick>(this);

    // put the camera back on the player
    if (auto* ci = ClientInstance::get())
    {
        if (auto* player = ci->getLocalPlayer())
        {
            if (auto* camera = player->getCameraComponent())
                camera->mOrigin = *player->getPos() + glm::vec3(0.f, 1.62f, 0.f);
        }
    }

    mCameraPos = glm::vec3(0.f);
    mBodyPos = glm::vec3(0.f);
    mStarted = false;
}

void Freecam::onBaseTick(BaseTickEvent& event)
{
    auto* player = event.mActor;
    if (!player) return;

    auto* camera = player->getCameraComponent();
    auto* rotation = player->getActorRotationComponent();
    if (!camera || !rotation) return;

    if (!mStarted)
    {
        // start from the eyes so the view does not jump when the module turns on
        mBodyPos = *player->getPos();
        mCameraPos = mBodyPos + glm::vec3(0.f, 1.62f, 0.f);
        mStarted = true;
        if (mNotify.mValue) ChatUtils::displayClientMessage("§7Freecam: §fWASD to fly, SPACE/SHIFT for up and down");
    }

    const float yaw = rotation->mYaw * 3.14159265f / 180.f;
    const float pitch = rotation->mPitch * 3.14159265f / 180.f;
    const float speed = mSpeed.mValue;

    // the horizontal basis ignores pitch so flying stays level with W/S
    const glm::vec3 forward(-std::sin(yaw), 0.f, std::cos(yaw));
    const glm::vec3 right(std::cos(yaw), 0.f, std::sin(yaw));
    const glm::vec3 look(-std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch));

    if (Keyboard::mPressedKeys['W']) mCameraPos += forward * speed;
    if (Keyboard::mPressedKeys['S']) mCameraPos -= forward * speed;
    if (Keyboard::mPressedKeys['D']) mCameraPos += right * speed;
    if (Keyboard::mPressedKeys['A']) mCameraPos -= right * speed;
    if (Keyboard::mPressedKeys[VK_SPACE]) mCameraPos.y += speed;
    if (Keyboard::mPressedKeys[VK_SHIFT]) mCameraPos.y -= speed;

    // sprinting doubles the speed, sneaking halves it
    if (Keyboard::mPressedKeys[VK_CONTROL]) mCameraPos += look * speed * 0.5f;

    // The renderer reads the camera component; writing it here moves the view
    // without touching the body. The quaternion is left alone so the camera
    // still looks where the player looks.
    camera->mOrigin = mCameraPos;

    if (mHideBody.mValue)
    {
        // Keep the body where freecam started: the camera is already detached, so
        // only the velocity has to be killed for the player to stand still.
        if (auto* state = player->getStateVectorComponent())
        {
            state->mVelocity = glm::vec3(0.f);
            state->mPos = mBodyPos;
        }
    }
}
