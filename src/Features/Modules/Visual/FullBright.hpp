#pragma once
// FullBright - removes darkness.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FullBright : public ModuleBase<FullBright>
{
public:
    // Horion: registerFloatSetting("Intensity", &intensity, intensity, -25.f, 25.f),
    // and while the module is on the gamma option is written to 10.
    NumberSetting mIntensity = NumberSetting("Intensity", "Extra brightness on top of the gamma", 0.f, -25.f, 25.f,
                                             1.f);
    BoolSetting mWriteGamma = BoolSetting("Write Gamma", "Push the gamma option to 10 while enabled", true);

    FullBright() : ModuleBase<FullBright>("FullBright", "Puts your gamma to max", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mIntensity, &mWriteGamma);
        mNames = {{Lowercase, "fullbright"},
                  {LowercaseSpaced, "full bright"},
                  {Normal, "FullBright"},
                  {NormalSpaced, "Full Bright"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override
    {
        return "intensity " + std::to_string(static_cast<int>(mIntensity.mValue));
    }

private:
    float mOriginalGamma = -1.f;
};
