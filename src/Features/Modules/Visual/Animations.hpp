#pragma once
//
// Created by vastrakai on 7/18/2024.
//

#include <Features/Modules/Module.hpp>

class Animations : public ModuleBase<Animations> {
public:
    enum class Animation {
        Default,
        Blocking,
        Flow,
        Custom,
        Test
    };
    EnumSettingT<Animation> mAnimation = EnumSettingT("Animation", "The animation to use", Animation::Blocking, "Default", "Blocking", "Flow", "Custom", "Test");
    NumberSetting mSwingTime = NumberSetting("Swing Time", "The time it takes to swing your arm", 6.f, 0.f, 20.0f, 1.f);
    BoolSetting mNoSwitchAnimation = BoolSetting("No Switch Animation", "Disables the switch animation", true);
    BoolSetting mFluxSwing = BoolSetting("Flux Swing", "Flux Client styled swinging", true);
    BoolSetting mThirdPersonBlock = BoolSetting("3rd person", "Displays 3rd person animations", false);
    // Holds the rotation for third person blocking, if you need to play with it, simply add da settings
    NumberSetting mXRot = NumberSetting("X Rotation", "The custom X rotation value. (default: 0)", -57.f, -360.f, 360.f, 0.01f);
    NumberSetting mYRot = NumberSetting("Y Rotation", "The custom Y rotation value. (default: 0)", -45.16f, -360.f, 360.f, 0.01f);
    NumberSetting mZRot = NumberSetting("Z Rotation", "The custom Z rotation value. (default: 0)", 13.14f, -360.f, 360.f, 0.01f);
    BoolSetting mCustomSwingAngle = BoolSetting("Custom Swing Angle", "Changes the swing angle", true);
    BoolSetting mOnlyOnBlock = BoolSetting("Only on Block", "Only changes the swing angle when blocking", false);
    NumberSetting mSwingAngleSetting = NumberSetting("Swing Angle", "The custom swing angle value. (default: -80)", -31.f, -360.f, 360.f, 0.01f);
    BoolSetting mSmallItems = BoolSetting("Small Items", "Makes items smaller", true);

    // --- AuraLB animation settings ---

    // How smoothly the arm eases into (and out of) the blocking pose.
    NumberSetting mFlowSpeed = NumberSetting("Flow Speed", "The easing speed of the flow animation", 8.f, 0.5f, 30.f, 0.1f);
    // The amount the arm is pulled back while blocking.
    NumberSetting mFlowOffset = NumberSetting("Flow Offset", "How far the arm is pulled back", 0.15f, -1.f, 1.f, 0.01f);
    // Whether the blocking pose should follow the swing progress.
    BoolSetting mFlowFollowSwing = BoolSetting("Flow Follows Swing", "The blocking pose reacts to the swing progress", true);
    // Custom matrix rotation values for the Custom animation.
    NumberSetting mCustomPitch = NumberSetting("Custom Pitch", "The pitch of the custom block animation", -57.f, -360.f, 360.f, 0.01f);
    NumberSetting mCustomYaw = NumberSetting("Custom Yaw", "The yaw of the custom block animation", -45.16f, -360.f, 360.f, 0.01f);
    NumberSetting mCustomRoll = NumberSetting("Custom Roll", "The roll of the custom block animation", 13.14f, -360.f, 360.f, 0.01f);
    // Scales the held item while blocking.
    NumberSetting mItemScale = NumberSetting("Item Scale", "Scales the item while blocking", 1.05f, 0.5f, 2.f, 0.01f);

    Animations() : ModuleBase("Animations", "Change your animations!", ModuleCategory::Visual, 0, false)
    {
        addSettings(
            &mAnimation,
            &mSwingTime,
            &mNoSwitchAnimation,
            &mFluxSwing,
            &mThirdPersonBlock,
            // &mXRot,
            // &mYRot,
            // &mZRot,
            &mCustomSwingAngle,
            &mOnlyOnBlock,
            &mSwingAngleSetting,
            &mSmallItems,
            &mFlowSpeed,
            &mFlowOffset,
            &mFlowFollowSwing,
            &mCustomPitch,
            &mCustomYaw,
            &mCustomRoll,
            &mItemScale
        );

        VISIBILITY_CONDITION(mOnlyOnBlock, mCustomSwingAngle.mValue);
        VISIBILITY_CONDITION(mSwingAngleSetting, mCustomSwingAngle.mValue);

        VISIBILITY_CONDITION(mFlowSpeed, mAnimation.mValue == Animation::Flow);
        VISIBILITY_CONDITION(mFlowOffset, mAnimation.mValue == Animation::Flow);
        VISIBILITY_CONDITION(mFlowFollowSwing, mAnimation.mValue == Animation::Flow);
        VISIBILITY_CONDITION(mCustomPitch, mAnimation.mValue == Animation::Custom);
        VISIBILITY_CONDITION(mCustomYaw, mAnimation.mValue == Animation::Custom);
        VISIBILITY_CONDITION(mCustomRoll, mAnimation.mValue == Animation::Custom);
        VISIBILITY_CONDITION(mItemScale, mAnimation.mValue != Animation::Default);

        mNames = {
            {Lowercase, "animations"},
            {LowercaseSpaced, "animations"},
            {Normal, "Animations"},
            {NormalSpaced, "Animations"}
        };
    }

    int mSwingDuration = 0.f;
    int mOldSwingDuration = 0.f;
    float* mSwingAngle = nullptr;
    bool mShouldBlock = false;

    // Smoothed blocking pose, driven by the AuraLB flow animation.
    float mFlowBlend = 0.f;
    float mFlowPitch = 0.f;
    float mFlowYaw = 0.f;
    float mFlowRoll = 0.f;

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onSwingDurationEvent(class SwingDurationEvent& event);
    void onBoneRenderEvent(class BoneRenderEvent& event);
    void onBobHurtEvent(class BobHurtEvent& event);
};