#pragma once
// Glide - Horion's glide: a fixed vertical speed you can adjust with space and
// sneak while it is on.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Glide : public ModuleBase<Glide>
{
public:
    // Horion: registerFloatSetting("value", &glideMod, glideMod, -2, 1)
    NumberSetting mValue = NumberSetting("Value", "Vertical speed while gliding", 0.06f, -1.f, 1.f, 0.01f);

    Glide() : ModuleBase<Glide>("Glide", "Float down", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mValue);
        mNames = {{Lowercase, "glide"}, {LowercaseSpaced, "glide"}, {Normal, "Glide"}, {NormalSpaced, "Glide"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    // Horion prints the effective value in the module name
    std::string getSettingDisplay() override { return trim(mEffective); }

private:
    static std::string trim(float value)
    {
        char buffer[16];
        snprintf(buffer, sizeof(buffer), "%.2f", value);
        return buffer;
    }

    float mEffective = 0.06f;
};
