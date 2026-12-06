#pragma once
// Nuker - breaks blocks around you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Nuker : public ModuleBase<Nuker>
{
public:
    NumberSetting mRadius = NumberSetting("Radius", "Block radius to break", 4.f, 1.f, 8.f, 1.f);
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between breaks", 60.f, 0.f, 500.f, 5.f);
    BoolSetting mOresOnly = BoolSetting("Ores Only", "Only break ore blocks", false);
    BoolSetting mFlatten = BoolSetting("Flatten", "Only break blocks above your feet", false);

    Nuker() : ModuleBase<Nuker>("Nuker", "Break multiple blocks at once", ModuleCategory::World, VK_NUMPAD5, false)
    {
        addSettings(&mRadius, &mDelay, &mOresOnly, &mFlatten);
        mNames = {{Lowercase, "nuker"}, {LowercaseSpaced, "nuker"}, {Normal, "Nuker"}, {NormalSpaced, "Nuker"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRadius.mValue)) + " blocks"; }

private:
    uint64_t mLastBreak = 0;
};
