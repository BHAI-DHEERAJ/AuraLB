#pragma once
// NightMode - makes the world brighter at night.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NightMode : public ModuleBase<NightMode>
{
public:
    NumberSetting mGamma = NumberSetting("Gamma", "Brightness applied while enabled", 4.f, 1.f, 10.f, 0.5f);

    NightMode() : ModuleBase<NightMode>("NightMode", "Darkens the environment", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mGamma);
        mNames = {{Lowercase, "nightmode"},
                  {LowercaseSpaced, "night mode"},
                  {Normal, "NightMode"},
                  {NormalSpaced, "Night Mode"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mGamma.mValue).substr(0, 4); }

private:
    float mOriginalGamma = -1.f;
};
