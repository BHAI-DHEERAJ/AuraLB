#pragma once
// VanillaPlus - small quality tweaks, Horion's "Vanilla+" module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class VanillaPlus : public ModuleBase<VanillaPlus>
{
public:
    BoolSetting mFastItemLerp = BoolSetting("Fast Item Lerp", "Move dropped and flying items faster", true);
    BoolSetting mSmoothCamera = BoolSetting("Smooth Camera", "Interpolate the camera instead of snapping", false);
    NumberSetting mCameraSpeed = NumberSetting("Camera Speed", "Smoothing strength", 12.f, 1.f, 40.f, 1.f);

    VanillaPlus() : ModuleBase<VanillaPlus>("VanillaPlus", "Tweaks the minecraft experience", ModuleCategory::Misc, 0,
                                            false)
    {
        addSettings(&mFastItemLerp, &mSmoothCamera, &mCameraSpeed);
        mNames = {{Lowercase, "vanillaplus"},
                  {LowercaseSpaced, "vanilla plus"},
                  {Normal, "VanillaPlus"},
                  {NormalSpaced, "Vanilla Plus"},
                  {Normal, "Vanilla+"},
                  {NormalSpaced, "Vanilla+"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    // True while dropped items should be interpolated quickly.
    static bool fastLerp();
};
