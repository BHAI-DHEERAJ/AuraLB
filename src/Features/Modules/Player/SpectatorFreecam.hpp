#pragma once
//
// AuraLB - Spectator Freecam
//
// A true spectator camera. The camera detaches from the player completely
// and flies around on its own, the same way the vanilla spectator mode
// does. Because the player entity never moves, the server sees nothing at
// all: no position packets, no rotation packets, no lagback.
//
// The camera uses the game's own free camera (CameraMode::Free, the
// "minecraft:free" view) and drives it directly. The camera avoidance
// component is removed so that the camera does not get pushed out of walls,
// which is what lets it travel through blocks.
//

#include <Features/Modules/Module.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Actor/Components/CameraComponent.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/ActorHeadRotationComponent.hpp>

class SpectatorFreecam : public ModuleBase<SpectatorFreecam>
{
public:
    enum class Mode
    {
        Spectator, // Camera detaches, the player stays exactly where it is.
        Attached,  // Camera follows the player but can be nudged around.
    };

    EnumSettingT<Mode> mMode = EnumSettingT<Mode>(
        "Mode",
        "Spectator: the camera flies free and the server sees nothing\n"
        "Attached: the camera is bound to the player",
        Mode::Spectator, "Spectator", "Attached");

    NumberSetting mSpeed = NumberSetting("Speed", "How fast the camera moves", 5.5f, 0.1f, 20.0f, 0.1f);
    NumberSetting mVerticalSpeed = NumberSetting("Vertical Speed", "How fast the camera moves up and down", 1.f, 0.1f, 10.0f, 0.1f);
    BoolSetting mNoClip = BoolSetting("No Clip", "Lets the camera travel through walls and blocks", true);
    BoolSetting mHidePlayer = BoolSetting("Hide Player", "Hides your own player model while the camera is detached", true);
    BoolSetting mFollowRotation = BoolSetting("Follow Rotation", "The camera keeps looking in the direction the player is looking. When this is off the mouse steers the camera on its own, like the spectator camera", false);
    BoolSetting mVerticalLock = BoolSetting("Vertical Lock", "Keeps the camera at a fixed height", false);
    BoolSetting mFreezePlayerRotation = BoolSetting("Freeze Player Rotation", "Keeps your player from turning while the camera flies, so the server does not see you looking around", true);
    NumberSetting mVerticalLockHeight = NumberSetting("Lock Height", "The height the camera is locked to", 64.f, -64.f, 320.f, 1.f);

    SpectatorFreecam() : ModuleBase<SpectatorFreecam>("SpectatorFreecam", "A spectator camera that flies free and moves through walls", ModuleCategory::Player, 0, false) {
        addSettings(
            &mMode,
            &mSpeed,
            &mVerticalSpeed,
            &mNoClip,
            &mHidePlayer,
            &mFollowRotation,
            &mVerticalLock,
            &mVerticalLockHeight,
            &mFreezePlayerRotation
        );

        mNames = {
            {Lowercase, "spectatorfreecam"},
            {LowercaseSpaced, "spectator freecam"},
            {Normal, "SpectatorFreecam"},
            {NormalSpaced, "Spectator Freecam"}
        };
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onRenderEvent(class RenderEvent& event);
    void onLookInputEvent(class LookInputEvent& event);
    void onPacketOutEvent(class PacketOutEvent& event);

    std::string getSettingDisplay() override {
        return mMode.mValues[mMode.as<int>()];
    }

private:
    // The position and rotation the camera is at. These are the values the
    // free camera component is driven with every frame.
    glm::vec3 mCameraPos = glm::vec3(0, 0, 0);
    glm::vec2 mCameraRot = glm::vec2(0, 0); // yaw, pitch in radians

    // Where the camera was before the last movement step, used to smooth the
    // motion out so it does not look like it teleports.
    glm::vec3 mPrevCameraPos = glm::vec3(0, 0, 0);

    // The player position and rotation captured when the module was enabled,
    // so that it can be restored when the module is disabled.
    glm::vec3 mPlayerPos = glm::vec3(0, 0, 0);
    glm::vec2 mPlayerRot = glm::vec2(0, 0);
    glm::vec2 mOriginalRotRads = glm::vec2(0, 0);

    // The head rotation of the player, kept still while the camera flies so
    // that the server does not see the player looking around.
    float mFrozenHeadYaw = 0.f;

    // The free camera component that the module drives.
    CameraComponent* mFreeCamera = nullptr;

    // Whether the free camera has been found yet. The camera components live
    // in an entity registry, the free camera is one of them.
    bool mHasFreeCamera = false;

    // Whether the camera avoidance component was removed by this module, so
    // that it can be restored when the module is disabled.
    bool mRemovedAvoidance = false;

    // Set while the module is disabled, so the look input can restore the
    // original rotation.
    bool mResetRot = false;

    // Finds the free camera component and its entity id.
    bool findFreeCamera();

    // Moves the camera according to the pressed keys.
    void updateMovement(float deltaTime);

    // Writes the current camera position and rotation into the free camera.
    void applyCamera();

    // Restores the camera avoidance component.
    void restoreAvoidance();
};
