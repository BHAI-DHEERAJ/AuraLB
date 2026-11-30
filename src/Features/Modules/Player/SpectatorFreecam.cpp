//
// AuraLB - Spectator Freecam
//
// A true spectator camera. The camera detaches from the player completely
// and flies around on its own, the same way the vanilla spectator mode
// does. Because the player entity never moves, the server sees nothing at
// all: no position packets, no rotation packets, no lagback.
//
// How it works
// ------------
// The game keeps several cameras in the player's entity registry, one per
// view mode. The one used by the vanilla spectator is the "minecraft:free"
// view, which the game already knows how to fly around freely. This module
// drives that camera directly:
//
//   * The camera position is kept here and written into the free camera
//     component every frame.
//   * The camera rotation is written into the camera direct look component,
//     which is what the game uses for the free camera as well.
//   * The camera avoidance component is removed so the camera is not pushed
//     out of walls, which is what makes it able to travel through blocks.
//
// The player's own position and rotation are never touched, so the server
// receives the exact same movement packets it would receive without the
// module.
//

#include "SpectatorFreecam.hpp"

#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Features/Events/LookInputEvent.hpp>
#include <Features/Events/PacketOutEvent.hpp>

#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Options.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/EntityContext.hpp>
#include <SDK/Minecraft/Actor/Components/FlagComponent.hpp>
#include <SDK/Minecraft/MinecraftSim.hpp>
#include <SDK/Minecraft/Network/MinecraftPackets.hpp>
#include <SDK/Minecraft/Network/Packets/MovePlayerPacket.hpp>
#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>

#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

#include <algorithm>
#include <cmath>

void SpectatorFreecam::onEnable()
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player)
    {
        setEnabled(false);
        return;
    }

    gFeatureManager->mDispatcher->listen<BaseTickEvent, &SpectatorFreecam::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &SpectatorFreecam::onRenderEvent>(this);
    gFeatureManager->mDispatcher->listen<LookInputEvent, &SpectatorFreecam::onLookInputEvent>(this);
    gFeatureManager->mDispatcher->listen<PacketOutEvent, &SpectatorFreecam::onPacketOutEvent>(this);

    // Start the camera where the player is.
    const glm::vec3* pos = player->getPos();
    if (pos)
    {
        mCameraPos = *pos;
        mPrevCameraPos = *pos;
    }

    // Remember the direct look rotation so it can be restored later.
    auto* directLook = player->getCameraDirectLookComponent();
    if (directLook)
    {
        mOriginalRotRads = directLook->mRotRads;
        mCameraRot = mOriginalRotRads;
    }

    mResetRot = false;

    // Remember the head rotation, so that it can be kept still while the
    // camera flies.
    auto* headRot = player->getActorHeadRotationComponent();
    if (headRot)
    {
        mFrozenHeadYaw = headRot->mHeadRot;
    }

    // The camera avoidance component is what keeps the camera from ending up
    // inside a wall. Removing it is what allows the camera to travel through
    // blocks.
    if (mNoClip.mValue)
    {
        for (auto&& [id, cameraComponent] : player->mContext.mRegistry->view<CameraComponent>().each())
        {
            if (cameraComponent.getMode() != CameraMode::ThirdPerson &&
                cameraComponent.getMode() != CameraMode::ThirdPersonFront &&
                cameraComponent.getMode() != CameraMode::Free)
            {
                continue;
            }

            auto storage = player->mContext.mRegistry->assure_t<CameraAvoidanceComponent>();
            if (storage && storage->contains(id))
            {
                storage->remove(id);
                mRemovedAvoidance = true;
            }
        }
    }

    // The camera needs to be the one that gets rendered.
    player->setFlag<RenderCameraComponent>(true);

    // Hide our own player model while the camera is detached, otherwise it
    // stays in the middle of the screen where the camera is.
    if (mHidePlayer.mValue && mMode.mValue == Mode::Spectator)
    {
        player->setFlag<CameraRenderPlayerModelComponent>(false);
    }
}

void SpectatorFreecam::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &SpectatorFreecam::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &SpectatorFreecam::onRenderEvent>(this);
    gFeatureManager->mDispatcher->deafen<LookInputEvent, &SpectatorFreecam::onLookInputEvent>(this);
    gFeatureManager->mDispatcher->deafen<PacketOutEvent, &SpectatorFreecam::onPacketOutEvent>(this);

    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return;

    restoreAvoidance();

    // Restore the player's own model.
    player->setFlag<CameraRenderPlayerModelComponent>(true);

    // Put the rotation the game produced back, so the player does not keep
    // looking at wherever the camera was pointing.
    mResetRot = true;

    mFreeCamera = nullptr;
    mHasFreeCamera = false;
}

void SpectatorFreecam::restoreAvoidance()
{
    if (!mRemovedAvoidance) return;

    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return;

    for (auto&& [id, cameraComponent] : player->mContext.mRegistry->view<CameraComponent>().each())
    {
        if (cameraComponent.getMode() != CameraMode::ThirdPerson &&
            cameraComponent.getMode() != CameraMode::ThirdPersonFront &&
            cameraComponent.getMode() != CameraMode::Free)
        {
            continue;
        }

        auto storage = player->mContext.mRegistry->assure_t<CameraAvoidanceComponent>();
        if (storage && !storage->contains(id))
        {
            storage->emplace(id, CameraAvoidanceComponent());
        }
    }

    mRemovedAvoidance = false;
}

bool SpectatorFreecam::findFreeCamera()
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return false;

    for (auto&& [id, cameraComponent] : player->mContext.mRegistry->view<CameraComponent>().each())
    {
        if (cameraComponent.getMode() == CameraMode::Free)
        {
            (void)id;
            mFreeCamera = &cameraComponent;
            mHasFreeCamera = true;
            return true;
        }
    }

    return false;
}

void SpectatorFreecam::onBaseTickEvent(BaseTickEvent& event)
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player)
    {
        setEnabled(false);
        return;
    }

    if (!mHasFreeCamera)
    {
        if (!findFreeCamera())
        {
            // The free camera is not in the registry yet. This happens for a
            // moment after the player joins. Try again next tick.
            return;
        }
    }

    float deltaTime = 0.f;
    auto* sim = ClientInstance::get()->getMinecraftSim();
    if (sim)
    {
        auto* gameSim = sim->getGameSim();
        if (gameSim) deltaTime = gameSim->mDeltaTime;
    }
    if (deltaTime <= 0.f) deltaTime = 1.f / 60.f;

    updateMovement(deltaTime);
    applyCamera();
}

void SpectatorFreecam::updateMovement(float deltaTime)
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return;

    mPrevCameraPos = mCameraPos;

    glm::vec3 motion = glm::vec3(0, 0, 0);

    auto& keyboard = *ClientInstance::get()->getKeyboardSettings();

    const bool forward = Keyboard::mPressedKeys[keyboard["key.forward"]];
    const bool back = Keyboard::mPressedKeys[keyboard["key.back"]];
    const bool left = Keyboard::mPressedKeys[keyboard["key.left"]];
    const bool right = Keyboard::mPressedKeys[keyboard["key.right"]];
    const bool jump = Keyboard::mPressedKeys[keyboard["key.jump"]];
    const bool sneak = Keyboard::mPressedKeys[keyboard["key.sneak"]];

    // The movement is relative to the direction the camera looks at. The
    // rotation is in radians, so it is used directly here.
    const float yaw = mCameraRot.x;
    const float sinYaw = std::sin(yaw);
    const float cosYaw = std::cos(yaw);

    // The forward direction of the camera on the XZ plane.
    const glm::vec3 forwardDir = glm::vec3(-sinYaw, 0.f, cosYaw);
    // The right direction of the camera on the XZ plane.
    const glm::vec3 rightDir = glm::vec3(cosYaw, 0.f, sinYaw);

    if (forward) motion += forwardDir * mSpeed.mValue;
    if (back) motion -= forwardDir * mSpeed.mValue;
    if (right) motion += rightDir * mSpeed.mValue;
    if (left) motion -= rightDir * mSpeed.mValue;

    if (jump)
    {
        motion.y += mVerticalSpeed.mValue;
    }
    else if (sneak)
    {
        motion.y -= mVerticalSpeed.mValue;
    }

    mCameraPos += motion * deltaTime;

    if (mVerticalLock.mValue)
    {
        mCameraPos.y = mVerticalLockHeight.mValue;
    }
}

void SpectatorFreecam::applyCamera()
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return;

    if (!mFreeCamera) return;

    // Write the camera position into the free camera component. This is what
    // the renderer uses to build the view matrix.
    mFreeCamera->mOrigin = mCameraPos;

    // The rotation is written into the camera direct look component, which is
    // the component that holds the rotation for the free camera as well. When
    // the camera follows the player the game has already written the right
    // value there, so it is left alone.
    if (!mFollowRotation.mValue)
    {
        auto* directLook = player->getCameraDirectLookComponent();
        if (directLook)
        {
            directLook->mRotRads = mCameraRot;
        }
    }
}

void SpectatorFreecam::onLookInputEvent(LookInputEvent& event)
{
    if (mResetRot)
    {
        // The module was disabled, put the original rotation back.
        auto player = ClientInstance::get()->getLocalPlayer();
        if (player)
        {
            auto* directLook = player->getCameraDirectLookComponent();
            if (directLook)
            {
                directLook->mRotRads = mOriginalRotRads;
            }
        }
        mResetRot = false;
        return;
    }

    if (mMode.mValue != Mode::Spectator) return;

    // The free camera is the one that the game hands us in the event. Using
    // it means the module always drives the camera that the game considers
    // to be the free camera.
    if (event.mFreeCamera)
    {
        mFreeCamera = event.mFreeCamera;
    }

    // The camera has its own rotation, the same way the spectator camera
    // does. The look delta that the game produced this frame is applied to
    // it, so the mouse steers the camera and not the player.
    if (event.mCameraDirectLookComponent)
    {
        if (mFollowRotation.mValue)
        {
            // The camera keeps looking in the same direction as the player.
            mCameraRot = event.mCameraDirectLookComponent->mRotRads;
        }
        else
        {
            mCameraRot.x -= event.mVec2.x;
            mCameraRot.y -= event.mVec2.y;

            // The pitch is clamped, so the camera cannot flip over.
            mCameraRot.y = std::clamp(mCameraRot.y, -1.5533f, 1.5533f);
        }
    }

    // Apply the camera position right away, so that the camera does not lag
    // one frame behind the movement.
    applyCamera();
}

void SpectatorFreecam::onRenderEvent(RenderEvent& event)
{
    auto player = ClientInstance::get()->getLocalPlayer();
    if (!player) return;

    if (mMode.mValue != Mode::Spectator) return;

    // Keep the player model hidden while the camera is detached.
    if (mHidePlayer.mValue)
    {
        player->setFlag<CameraRenderPlayerModelComponent>(false);
    }
}

void SpectatorFreecam::onPacketOutEvent(PacketOutEvent& event)
{
    if (mMode.mValue != Mode::Spectator) return;
    if (!mFreezePlayerRotation.mValue) return;

    // The player must not turn while the camera flies. The head rotation in
    // the movement packets is put back to what it was when the module was
    // enabled, so that the server sees the player standing still and looking
    // the same way, exactly like the vanilla spectator camera.
    if (event.mPacket->getId() == PacketID::PlayerAuthInput)
    {
        auto* paip = event.getPacket<PlayerAuthInputPacket>();
        paip->mYHeadRot = mFrozenHeadYaw;
    }
    else if (event.mPacket->getId() == PacketID::MovePlayer)
    {
        auto* mpp = event.getPacket<MovePlayerPacket>();
        mpp->mYHeadRot = mFrozenHeadYaw;
    }
}
