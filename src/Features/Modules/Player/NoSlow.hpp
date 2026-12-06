#pragma once
// NoSlow - removes the slowdown from eating, blocking and using items.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoSlow : public ModuleBase<NoSlow>
{
public:
    BoolSetting mFood = BoolSetting("While Eating", "Keep walking while eating", true);
    BoolSetting mItems = BoolSetting("While Using Items", "Keep walking while using any item", true);

    NoSlow() : ModuleBase<NoSlow>("NoSlow", "Don't get slowed down while eating or using items", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mFood, &mItems);
        mNames = {{Lowercase, "noslow"},
                  {LowercaseSpaced, "no slow"},
                  {Normal, "NoSlow"},
                  {NormalSpaced, "No Slow"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mItems.mValue ? "items" : "food"; }
};
