#pragma once
// Reach - extends the distance blocks and entities can be interacted with.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Reach : public ModuleBase<Reach>
{
public:
    NumberSetting mEntityRange =
        NumberSetting("Entity Range", "Maximum distance to attack entities from", 6.5f, 3.f, 9999.f, 0.1f);
    NumberSetting mBlockRange =
        NumberSetting("Block Range", "Maximum distance to interact with blocks from", 7.f, 4.f, 9999.f, 0.1f);
    BoolSetting mOnlyWhileAttacking =
        BoolSetting("Only While Attacking", "Only extend the reach while an entity is in sight", false);

    Reach() : ModuleBase<Reach>("Reach", "Extends your interaction range", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mEntityRange, &mBlockRange, &mOnlyWhileAttacking);
        mNames = {{Lowercase, "reach"}, {LowercaseSpaced, "reach"}, {Normal, "Reach"}, {NormalSpaced, "Reach"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mEntityRange.mValue).substr(0, 4) + " blocks"; }

private:
    void apply(bool entityOnly);
    bool mApplied = false;
};
