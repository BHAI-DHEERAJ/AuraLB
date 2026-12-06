#pragma once
// AirStuck - Horion's "become stuck": freezes the player exactly where they are.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AirStuck : public ModuleBase<AirStuck>
{
public:
    BoolSetting mFreezePosition = BoolSetting("Freeze Position", "Also pin the position, not just the velocity", true);

    AirStuck() : ModuleBase<AirStuck>("AirStuck", "Become stuck", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mFreezePosition);
        mNames = {{Lowercase, "airstuck"}, {LowercaseSpaced, "air stuck"}, {Normal, "AirStuck"}, {NormalSpaced, "Air Stuck"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    glm::vec3 mPos = glm::vec3(0.f);
    bool mHasPos = false;
};
