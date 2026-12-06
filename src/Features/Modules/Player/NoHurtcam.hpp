#pragma once
// NoHurtcam - removes the camera tilt when you take damage.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoHurtcam : public ModuleBase<NoHurtcam>
{
public:
    NumberSetting mRotation = NumberSetting("Rotation", "How much of the hurt rotation is kept (0 - 100%)", 0.f, 0.f,
                                            100.f, 5.f);

    NoHurtcam() : ModuleBase<NoHurtcam>("NoHurtcam", "Disables rotation of the camera when hit", ModuleCategory::Visual, 0,
                                        false)
    {
        addSettings(&mRotation);
        mNames = {{Lowercase, "nohurtcam"},
                  {LowercaseSpaced, "no hurt cam"},
                  {Normal, "NoHurtcam"},
                  {NormalSpaced, "No Hurtcam"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBobHurt(class BobHurtEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRotation.mValue)) + "%"; }
};
