#pragma once
// ChestAura - highlights and counts the containers around you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ChestAura : public ModuleBase<ChestAura>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Radius that is checked", 6.f, 2.f, 24.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two scans", 800.f, 100.f, 5000.f, 100.f);
    BoolSetting mThroughWalls = BoolSetting("Through Walls", "Also count containers you cannot see", true);
    BoolSetting mNotify = BoolSetting("Notify", "Report new containers in chat", true);

    ChestAura() : ModuleBase<ChestAura>("ChestAura", "Counts the containers around you", ModuleCategory::World, 0, false)
    {
        addSettings(&mRange, &mDelay, &mThroughWalls, &mNotify);
        mNames = {{Lowercase, "chestaura"},
                  {LowercaseSpaced, "chest aura"},
                  {Normal, "ChestAura"},
                  {NormalSpaced, "Chest Aura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + "m"; }

private:
    uint64_t mLastScan = 0;
    int mLastCount = 0;
};
