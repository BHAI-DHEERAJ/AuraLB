#pragma once
// FakeLag - holds your movement packets back in bursts.
//
// The packets the game hands to the hook are owned by the game, so they cannot
// be copied and replayed safely. Instead the module simply drops every auth
// input for the configured amount of time and then lets the next one through:
// the client keeps moving locally while the server only hears from you again
// when the burst ends, which is what makes you appear to lag behind.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FakeLag : public ModuleBase<FakeLag>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "How long each burst lasts (ms)", 250.f, 50.f, 2000.f, 10.f);
    BoolSetting mShowTimer = BoolSetting("Show Timer", "Draw the current burst", true);

    FakeLag() : ModuleBase<FakeLag>("FakeLag", "Delays your packets to fake lag", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDelay, &mShowTimer);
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
    bool mHolding = false;
    uint64_t mBurstStart = 0;
};
