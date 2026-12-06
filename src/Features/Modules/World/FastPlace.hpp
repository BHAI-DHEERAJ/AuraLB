#pragma once
// FastPlace - places blocks as fast as you can click.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class FastPlace : public ModuleBase<FastPlace>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two places", 35.f, 0.f, 400.f, 5.f);
    BoolSetting mOnlyRightClick = BoolSetting("Only Right Click", "Only place while the use button is held", true);

    FastPlace() : ModuleBase<FastPlace>("FastPlace", "Places blocks without the vanilla delay", ModuleCategory::World, 0, false)
    {
        addSettings(&mDelay, &mOnlyRightClick);
        mNames = {{Lowercase, "fastplace"},
                  {LowercaseSpaced, "fast place"},
                  {Normal, "FastPlace"},
                  {NormalSpaced, "Fast Place"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastPlace = 0;
};
