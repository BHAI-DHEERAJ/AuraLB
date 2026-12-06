#pragma once
// Freelook - look around without turning your body.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>
#include <Utils/Structs.hpp>

class Freelook : public ModuleBase<Freelook>
{
public:
    NumberSetting mSensitivity = NumberSetting("Sensitivity", "Mouse sensitivity while looking around", 1.f, 0.1f, 4.f, 0.1f);

    Freelook() : ModuleBase<Freelook>("Freelook", "Look around without changing your movement direction", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSensitivity);
        mNames = {{Lowercase, "freelook"},
                  {LowercaseSpaced, "free look"},
                  {Normal, "Freelook"},
                  {NormalSpaced, "Free Look"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onLookInput(class LookInputEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSensitivity.mValue).substr(0, 3) + "x"; }

private:
    glm::vec2 mPendingLook = glm::vec2(0.f);
};
