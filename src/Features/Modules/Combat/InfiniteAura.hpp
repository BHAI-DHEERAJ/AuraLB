#pragma once
// InfiniteAura - Horion's killaura with a reach the server will not measure.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class InfiniteAura : public ModuleBase<InfiniteAura>
{
public:
    BoolSetting mMultiAura = BoolSetting("Multiaura", "Hit every target in range", false);
    NumberSetting mRange = NumberSetting("Range", "Reach", 15.f, 15.f, 100.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Ticks between attacks", 15.f, 15.f, 20.f, 1.f);

    InfiniteAura()
        : ModuleBase<InfiniteAura>("InfiniteAura", "Killaura with infinite reach", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mMultiAura, &mRange, &mDelay);
        mNames = {{Lowercase, "infiniteaura"},
                  {LowercaseSpaced, "infinite aura"},
                  {Normal, "InfiniteAura"},
                  {NormalSpaced, "Infinite Aura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    int mDelayCounter = 0;
};
