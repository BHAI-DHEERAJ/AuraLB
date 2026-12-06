#pragma once
// Blink - holds your movement back and releases it at once.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Blink : public ModuleBase<Blink>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two releases", 400.f, 50.f, 3000.f, 50.f);
    BoolSetting mNotify = BoolSetting("Notify", "Show a chat message on every release", false);

    Blink() : ModuleBase<Blink>("Blink", "Stops you from sending packets and then sends them in a bunch", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDelay, &mNotify);
        mNames = {{Lowercase, "blink"},
                  {LowercaseSpaced, "blink"},
                  {Normal, "Blink"},
                  {NormalSpaced, "Blink"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mBurstStart = 0;
    bool mHolding = false;
};
