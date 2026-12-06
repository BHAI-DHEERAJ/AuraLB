#pragma once
// InventoryMove - keeps you walking while a container is open.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class InventoryMove : public ModuleBase<InventoryMove>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Speed multiplier while a screen is open", 1.f, 0.2f, 2.f, 0.05f);
    BoolSetting mOnlyInventory = BoolSetting("Only Inventory", "Only apply inside the inventory, not chat", true);

    InventoryMove() : ModuleBase<InventoryMove>("InventoryMove", "Move even though you have your inventory open", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mOnlyInventory);
        mNames = {{Lowercase, "inventorymove"},
                  {LowercaseSpaced, "inventory move"},
                  {Normal, "InventoryMove"},
                  {NormalSpaced, "Inventory Move"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4) + "x"; }
};
