#pragma once
// PacketLogger - prints the packets you send and receive to the console.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class PacketLogger : public ModuleBase<PacketLogger>
{
public:
    BoolSetting mIncoming = BoolSetting("Incoming", "Log packets from the server", true);
    BoolSetting mOutgoing = BoolSetting("Outgoing", "Log packets you send", true);
    NumberSetting mEvery = NumberSetting("Every", "Log every Nth packet", 50.f, 1.f, 500.f, 1.f);

    PacketLogger() : ModuleBase<PacketLogger>("PacketLogger", "Logs packets to the console", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mIncoming, &mOutgoing, &mEvery);
        mNames = {{Lowercase, "packetlogger"},
                  {LowercaseSpaced, "packet logger"},
                  {Normal, "PacketLogger"},
                  {NormalSpaced, "Packet Logger"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketIn(class PacketInEvent& event);
    void onPacketOut(class PacketOutEvent& event);

    std::string getSettingDisplay() override { return "console"; }

private:
    int mInCount = 0;
    int mOutCount = 0;
};
