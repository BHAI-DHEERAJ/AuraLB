#pragma once
// Tracers - lines from the bottom of the screen to every actor.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Tracers : public ModuleBase<Tracers>
{
public:
    BoolSetting mMobs = BoolSetting("Mobs", "Also trace mobs", false);
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to trace", 64.f, 8.f, 256.f, 4.f);

    Tracers() : ModuleBase<Tracers>("Tracers", "Draws lines to ESP highlighted entities", ModuleCategory::Visual, 'R', false)
    {
        addSettings(&mMobs, &mRange);
        mNames = {{Lowercase, "tracers"},
                  {LowercaseSpaced, "tracers"},
                  {Normal, "Tracers"},
                  {NormalSpaced, "Tracers"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + " blocks"; }
};
