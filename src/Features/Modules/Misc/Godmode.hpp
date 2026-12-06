#pragma once
// Godmode - regenerate health faster than anything can kill you, Horion's exploit.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Godmode : public ModuleBase<Godmode>
{
public:
    NumberSetting mRegenDelay = NumberSetting("Regen Delay", "Ticks between regen hits", 5.f, 1.f, 20.f, 1.f);
    NumberSetting mRegenValue = NumberSetting("Regen Value", "Health regenerated per hit", 5.f, 1.f, 20.f, 1.f);

    Godmode() : ModuleBase<Godmode>("Godmode", "Regen health so fast you won't die", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mRegenDelay, &mRegenValue);
        mNames = {{Lowercase, "godmode"},
                  {LowercaseSpaced, "god mode"},
                  {Normal, "Godmode"},
                  {NormalSpaced, "God Mode"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onPacketOut(class PacketOutEvent& event);

private:
    int mDelay = 0;
    float mSavedHealth = -1.f;
};
