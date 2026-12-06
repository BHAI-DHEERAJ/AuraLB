#pragma once
// ChestStealer - empties any container you open into your inventory.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ChestStealer : public ModuleBase<ChestStealer>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two items", 70.f, 0.f, 500.f, 5.f);
    NumberSetting mSlots = NumberSetting("Slots", "How many container slots are checked", 27.f, 9.f, 54.f, 1.f);
    BoolSetting mCloseWhenDone = BoolSetting("Close When Done", "Close the container once it is empty", false);

    ChestStealer() : ModuleBase<ChestStealer>("ChestStealer", "Automatically takes all items out of a chest", ModuleCategory::Player, 0, false)
    {
        addSettings(&mDelay, &mSlots, &mCloseWhenDone);
        mNames = {{Lowercase, "cheststealer"},
                  {LowercaseSpaced, "chest stealer"},
                  {Normal, "ChestStealer"},
                  {NormalSpaced, "Chest Stealer"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onContainerTick(class ContainerScreenTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mSlots.mValue)) + " slots"; }

private:
    bool moveToInventory(int containerSlot, int inventorySlot, class ItemStack* stack);
    int findFreeSlot();

    uint64_t mLastMove = 0;
    class ContainerScreenController* mController = nullptr;
};
