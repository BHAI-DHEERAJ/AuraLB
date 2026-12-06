#pragma once
// NoPacket - drops outgoing rotation packets.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoPacket : public ModuleBase<NoPacket>
{
public:
    BoolSetting mRotations = BoolSetting("Rotations", "Drop rotation only movement packets", true);
    BoolSetting mMovement = BoolSetting("Movement", "Drop every movement packet", false);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two drops", 50.f, 0.f, 500.f, 10.f);

    NoPacket() : ModuleBase<NoPacket>("NoPacket", "Prevents you from sending InventoryTransaction packets", ModuleCategory::Misc, VK_NUMPAD7, false)
    {
        addSettings(&mRotations, &mMovement, &mDelay);
        mNames = {{Lowercase, "nopacket"},
                  {LowercaseSpaced, "no packet"},
                  {Normal, "NoPacket"},
                  {NormalSpaced, "No Packet"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);

    std::string getSettingDisplay() override { return mMovement.mValue ? "movement" : "rotations"; }

private:
    uint64_t mLastDrop = 0;
};
