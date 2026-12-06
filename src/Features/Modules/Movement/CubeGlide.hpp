#pragma once
// CubeGlide - Horion's CubeCraft glide (was the "CubeGlide" mode of Fly).

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class CubeGlide : public ModuleBase<CubeGlide>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Glide speed", 1.f, 0.5f, 3.f, 0.1f);
    BoolSetting mGlide = BoolSetting("Glide", "Slow the fall while moving", true);

    CubeGlide() : ModuleBase<CubeGlide>("CubeGlide", "Glide on Cubecraft", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mGlide);
        mNames = {{Lowercase, "cubeglide"},
                  {LowercaseSpaced, "cube glide"},
                  {Normal, "CubeGlide"},
                  {NormalSpaced, "Cube Glide"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    uint64_t mLastBoost = 0;
};
