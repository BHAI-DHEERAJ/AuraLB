#pragma once
// AutoTool - swaps to the best tool for the block you are looking at.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoTool : public ModuleBase<AutoTool>
{
public:
    BoolSetting mHold = BoolSetting("While Mining", "Only swap while mining", true);
    BoolSetting mSwords = BoolSetting("Swords", "Treat swords as tools", true);

    AutoTool() : ModuleBase<AutoTool>("AutoTool", "Switches to the best tool for the block", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mHold, &mSwords);
        mNames = {{Lowercase, "autotool"},
                  {LowercaseSpaced, "auto tool"},
                  {Normal, "AutoTool"},
                  {NormalSpaced, "Auto Tool"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mHold.mValue ? "mining" : "always"; }
};
