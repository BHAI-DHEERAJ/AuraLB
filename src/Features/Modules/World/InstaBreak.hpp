#pragma once
// InstaBreak - breaks the block you are looking at instantly.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class InstaBreak : public ModuleBase<InstaBreak>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two breaks", 40.f, 0.f, 500.f, 5.f);
    BoolSetting mIgnoreBedrock = BoolSetting("Ignore Bedrock", "Never try to break bedrock", true);
    BoolSetting mFlatten = BoolSetting("Flatten", "Only break blocks at or below your feet", false);

    InstaBreak() : ModuleBase<InstaBreak>("InstaBreak", "Break any block instantly", ModuleCategory::World, VK_NUMPAD4, false)
    {
        addSettings(&mDelay, &mIgnoreBedrock, &mFlatten);
        mNames = {{Lowercase, "instabreak"},
                  {LowercaseSpaced, "insta break"},
                  {Normal, "InstaBreak"},
                  {NormalSpaced, "Insta Break"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastBreak = 0;
};
