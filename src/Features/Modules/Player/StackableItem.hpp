#pragma once
// StackableItem - lets normally unstackable items stack, Horion's player module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class StackableItem : public ModuleBase<StackableItem>
{
public:
    NumberSetting mStackSize = NumberSetting("Stack Size", "Max stack size written to the item", 64.f, 16.f, 64.f, 1.f);
    BoolSetting mStackByData = BoolSetting("Stack By Data", "Ignore the item's data when stacking", true);

    StackableItem()
        : ModuleBase<StackableItem>("StackableItem", "Stack items you normally wouldn't be able to stack (e. g. swords)",
                                    ModuleCategory::Player, 0, false)
    {
        addSettings(&mStackSize, &mStackByData);
        mNames = {{Lowercase, "stackableitem"},
                  {LowercaseSpaced, "stackable item"},
                  {Normal, "StackableItem"},
                  {NormalSpaced, "Stackable Item"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
};
