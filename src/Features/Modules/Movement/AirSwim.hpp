#pragma once
// AirSwim - swim through the air like you are in water.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AirSwim : public ModuleBase<AirSwim>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Upwards speed while swimming up", 0.32f, 0.f, 1.f, 0.01f);
    NumberSetting mSink = NumberSetting("Sink Speed", "Downwards speed while swimming down", 0.24f, 0.f, 1.f, 0.01f);

    AirSwim() : ModuleBase<AirSwim>("AirSwim", "Swim through the air with the jump and sneak keys", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mSink);
        mNames = {{Lowercase, "airswim"},
                  {LowercaseSpaced, "air swim"},
                  {Normal, "AirSwim"},
                  {NormalSpaced, "Air Swim"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }
};
