#pragma once
// FakeLag - holds outgoing auth input back and replays it later.
//
// The game only hands the hook a raw packet pointer that it frees again right
// after the hook returns, so the buffer stores copies instead. Auth input is
// the only packet type whose layout is fully known here, which is why the
// module only works on movement by default.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <vector>

#include <SDK/Minecraft/Network/Packets/PlayerAuthInputPacket.hpp>

class FakeLag : public ModuleBase<FakeLag>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "How long packets are held back (ms)", 250.f, 50.f, 2000.f, 10.f);
    BoolSetting mMovementOnly = BoolSetting("Movement Only", "Only delay auth input packets", true);
    BoolSetting mShowTimer = BoolSetting("Show Timer", "Draw the remaining buffer time", true);

    FakeLag() : ModuleBase<FakeLag>("FakeLag", "Delays your outgoing packets", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDelay, &mMovementOnly, &mShowTimer);
        mNames = {{Lowercase, "fakelag"},
                  {LowercaseSpaced, "fake lag"},
                  {Normal, "FakeLag"},
                  {NormalSpaced, "Fake Lag"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    struct Held
    {
        PlayerAuthInputPacket mPacket;
        uint64_t mSentTime;
    };

    void flush();

    std::vector<Held> mHeld;
    bool mFlushing = false;
};
