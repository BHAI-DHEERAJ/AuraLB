#pragma once
// NoFall - prevents fall damage.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoFall : public ModuleBase<NoFall>
{
public:
    enum class Mode
    {
        Spoof,
        Reset
    };

    EnumSettingT<Mode> mMode = EnumSettingT<Mode>("Mode", "Spoof: send a ground flag. Reset: reset the fall distance",
                                                  Mode::Spoof, "Spoof", "Reset");

    NoFall() : ModuleBase<NoFall>("NoFall", "Prevents you from taking falldamage", ModuleCategory::Movement, VK_NUMPAD3, false)
    {
        addSettings(&mMode);
        mNames = {{Lowercase, "nofall"},
                  {LowercaseSpaced, "no fall"},
                  {Normal, "NoFall"},
                  {NormalSpaced, "No Fall"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mMode.mValues[mMode.as<int>()]; }
};
