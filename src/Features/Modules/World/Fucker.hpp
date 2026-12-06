#pragma once
// Fucker - destroys the blocks you never want next to you (Horion's module).

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Fucker : public ModuleBase<Fucker>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Block radius to scan", 5.f, 1.f, 10.f, 1.f);
    BoolSetting mBeds = BoolSetting("Beds", "Destroy beds", true);
    BoolSetting mEggs = BoolSetting("Eggs", "Destroy dragon eggs", true);
    BoolSetting mCakes = BoolSetting("Cakes", "Eat (use) cakes", false);
    BoolSetting mTreasures = BoolSetting("Treasures", "Attack treasure entities", false);
    BoolSetting mChests = BoolSetting("Chests", "Destroy chests", false);
    BoolSetting mBarrels = BoolSetting("Barrels", "Destroy barrels", false);

    Fucker() : ModuleBase<Fucker>("Fucker", "Destroys certain blocks around you", ModuleCategory::Misc, VK_NUMPAD9, false)
    {
        addSettings(&mRange, &mBeds, &mEggs, &mCakes, &mTreasures, &mChests, &mBarrels);
        mNames = {{Lowercase, "fucker"}, {LowercaseSpaced, "fucker"}, {Normal, "Fucker"}, {NormalSpaced, "Fucker"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
};
