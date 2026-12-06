#pragma once
// NoWeb - removes the slowdown of cobwebs and sweet berry bushes.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoWeb : public ModuleBase<NoWeb>
{
public:
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed applied inside a web", 0.3f, 0.05f, 1.f, 0.01f);
    BoolSetting mLegit = BoolSetting("Legit", "Only remove the slowdown instead of adding speed", true);

    NoWeb() : ModuleBase<NoWeb>("NoWeb", "Walk through cobwebs at normal speed", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mSpeed, &mLegit);
        mNames = {{Lowercase, "noweb"},
                  {LowercaseSpaced, "no web"},
                  {Normal, "NoWeb"},
                  {NormalSpaced, "No Web"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return mLegit.mValue ? "legit" : "speed"; }
};
