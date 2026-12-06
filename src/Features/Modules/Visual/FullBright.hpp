#pragma once
// FullBright - removes darkness.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FullBright : public ModuleBase<FullBright>
{
public:
    NumberSetting mGamma = NumberSetting("Gamma", "Gamma value applied to the game options", 10.f, 1.f, 20.f, 0.5f);

    FullBright() : ModuleBase<FullBright>("FullBright", "Puts your gamma to max", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mGamma);
        mNames = {{Lowercase, "fullbright"},
                  {LowercaseSpaced, "full bright"},
                  {Normal, "FullBright"},
                  {NormalSpaced, "Full Bright"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "gamma " + std::to_string(static_cast<int>(mGamma.mValue)); }

private:
    float mOriginalGamma = -1.f;
};
