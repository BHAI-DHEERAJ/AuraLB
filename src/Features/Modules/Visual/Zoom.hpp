#pragma once
// Zoom - Horion's scroll wheel zoom, done through the fov the renderer reads.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Zoom : public ModuleBase<Zoom>
{
public:
    NumberSetting mAmount = NumberSetting("Zoom", "Field of view divisor", 4.f, 1.5f, 10.f, 0.5f);
    BoolSetting mSmooth = BoolSetting("Smooth", "Ease the fov in and out", true);

    Zoom() : ModuleBase<Zoom>("Zoom", "Zoom in by holding the module key", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mAmount, &mSmooth);
        mNames = {{Lowercase, "zoom"}, {LowercaseSpaced, "zoom"}, {Normal, "Zoom"}, {NormalSpaced, "Zoom"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    float mBaseFovX = -1.f;
    float mBaseFovY = -1.f;
    float mCurrent = 1.f; // 1 = zoomed out, smaller = zoomed in
};
