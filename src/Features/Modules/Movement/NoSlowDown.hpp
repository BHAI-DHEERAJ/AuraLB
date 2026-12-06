#pragma once
// NoSlowDown - stops items and blocks from slowing you down (Horion patches the
// slowdown multiplier; this clears it on the component instead).

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoSlowDown : public ModuleBase<NoSlowDown>
{
public:
    BoolSetting mItems = BoolSetting("Items", "No slowdown while eating or blocking", true);
    BoolSetting mBlocks = BoolSetting("Blocks", "No slowdown in cobwebs, soulsand and water", true);

    NoSlowDown() : ModuleBase<NoSlowDown>("NoSlowDown", "Don't get slowed down when blocking or eating",
                                          ModuleCategory::Movement, 0, false)
    {
        addSettings(&mItems, &mBlocks);
        mNames = {{Lowercase, "noslowdown"},
                  {LowercaseSpaced, "no slowdown"},
                  {Normal, "NoSlowDown"},
                  {NormalSpaced, "No Slow Down"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    float mOriginal = -1.f;
};
