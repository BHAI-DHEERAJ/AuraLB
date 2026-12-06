#pragma once
// InventoryCleaner - drops the junk out of your inventory, Horion's item filter.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class InventoryCleaner : public ModuleBase<InventoryCleaner>
{
public:
    BoolSetting mDropJunk = BoolSetting("Drop Junk", "Drop junk items", true);
    BoolSetting mKeepTools = BoolSetting("Keep Tools", "Never drop tools, weapons and armour", true);
    BoolSetting mKeepFood = BoolSetting("Keep Food", "Never drop food", true);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between drops", 120.f, 40.f, 1000.f, 20.f);

    InventoryCleaner() : ModuleBase<InventoryCleaner>("InventoryCleaner", "Automatically throws not needed stuff out of your inventory",
                                                      ModuleCategory::Player, 0, false)
    {
        addSettings(&mDropJunk, &mKeepTools, &mKeepFood, &mDelay);
        mNames = {{Lowercase, "inventorycleaner"},
                  {LowercaseSpaced, "inventory cleaner"},
                  {Normal, "InventoryCleaner"},
                  {NormalSpaced, "Inventory Cleaner"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "junk"; }

private:
    static bool isJunk(const std::string& name, const class Item* item);
    uint64_t mLastDrop = 0;
};
