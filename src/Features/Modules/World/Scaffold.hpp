#pragma once
// Scaffold - builds a platform below you while you walk.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <Utils/Structs.hpp>

class Scaffold : public ModuleBase<Scaffold>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between placements", 40.f, 0.f, 400.f, 5.f);
    BoolSetting mTower = BoolSetting("Tower", "Place blocks under you while jumping", true);
    BoolSetting mSneak = BoolSetting("Sneak", "Hold sneak so the block edges are visible", true);

    // Horion's switches
    BoolSetting mSpoof = BoolSetting("Spoof", "Switch to the block slot without showing it", false);
    BoolSetting mStaircase = BoolSetting("Staircase Mode", "Staircase down as you walk", false);

    Scaffold() : ModuleBase<Scaffold>("Scaffold", "Automatically build blocks beneath you", ModuleCategory::World, VK_NUMPAD1, false)
    {
        addSettings(&mDelay, &mTower, &mSneak, &mSpoof, &mStaircase);
        mNames = {{Lowercase, "scaffold"},
                  {LowercaseSpaced, "scaffold"},
                  {Normal, "Scaffold"},
                  {NormalSpaced, "Scaffold"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mTower.mValue ? "tower" : "walk"; }

private:
    void place();
    uint64_t mLastPlace = 0;
    glm::ivec3 mLastPos{INT32_MIN, INT32_MIN, INT32_MIN};
};
