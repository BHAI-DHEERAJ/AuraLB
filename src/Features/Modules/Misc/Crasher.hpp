#pragma once
// Crasher - Horion's Realm / server crasher.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Crasher : public ModuleBase<Crasher>
{
public:
    NumberSetting mValue = NumberSetting("Value", "Coordinate written into the packets", -1.f, -1.f, 1.f, 1.f);

    Crasher() : ModuleBase<Crasher>("Crasher", "Crash Realms Servers", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mValue);
        mNames = {{Lowercase, "crasher"},
                  {LowercaseSpaced, "crash er"},
                  {Normal, "Crasher"},
                  {NormalSpaced, "Crasher"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);
};
