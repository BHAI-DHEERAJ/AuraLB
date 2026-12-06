#pragma once
// Criticals - fakes the fall that the server needs to see for crits.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Criticals : public ModuleBase<Criticals>
{
public:
    enum class Mode
    {
        Jump,
        Packet
    };

    EnumSettingT<Mode> mMode =
        EnumSettingT<Mode>("Mode", "Jump: hops before attacking. Packet: edits the auth input", Mode::Jump, "Jump", "Packet");
    BoolSetting mHurtTime = BoolSetting("Only On Hurt", "Only crit while your hurt animation is playing", false);
    NumberSetting mHurtTimeWindow =
        NumberSetting("Hurt Window", "The hurt time to crit within (ticks)", 6.f, 1.f, 10.f, 1.f);

    Criticals() : ModuleBase<Criticals>("Criticals", "Each hit is a critical hit", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mMode, &mHurtTime, &mHurtTimeWindow);
        VISIBILITY_CONDITION(mHurtTimeWindow, mHurtTime.mValue);
        mNames = {{Lowercase, "criticals"},
                  {LowercaseSpaced, "criticals"},
                  {Normal, "Criticals"},
                  {NormalSpaced, "Criticals"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mMode.mValues[mMode.as<int>()]; }
};
