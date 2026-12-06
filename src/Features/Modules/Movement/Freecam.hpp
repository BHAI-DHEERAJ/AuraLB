#pragma once
// Freecam - detaches the camera from your body.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Freecam : public ModuleBase<Freecam>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Camera speed per tick", 0.5f, 0.05f, 3.f, 0.05f);
    BoolSetting mNotify = BoolSetting("Notify", "Show a chat message while active", true);

    Freecam() : ModuleBase<Freecam>("Freecam", "Flies the camera away from your body", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mNotify);
        mNames = {{Lowercase, "freecam"},
                  {LowercaseSpaced, "free cam"},
                  {Normal, "Freecam"},
                  {NormalSpaced, "Free Cam"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }

private:
    glm::vec3 mCameraPos = glm::vec3(0.f);
};
