#pragma once
// RainbowSky - cycles the sky colour, Horion's visual module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class RainbowSky : public ModuleBase<RainbowSky>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Colour cycle speed", 1.f, 0.1f, 5.f, 0.1f);
    NumberSetting mSaturation = NumberSetting("Saturation", "Colour saturation", 0.8f, 0.f, 1.f, 0.05f);

    RainbowSky() : ModuleBase<RainbowSky>("RainbowSky", "Makes your sky look rainbow!", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mSpeed, &mSaturation);
        mNames = {{Lowercase, "rainbowsky"},
                  {LowercaseSpaced, "rainbow sky"},
                  {Normal, "RainbowSky"},
                  {NormalSpaced, "Rainbow Sky"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    // The colour of the sky this frame, used by the fog/sky tint.
    static ImU32 skyColor();
};
