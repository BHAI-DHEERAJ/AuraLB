#pragma once
// AntiVoid - stops you from falling into the void.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <Utils/Structs.hpp>

class AntiVoid : public ModuleBase<AntiVoid>
{
public:
    NumberSetting mHeight = NumberSetting("Height", "Y level below which you are caught", -55.f, -80.f, 20.f, 1.f);
    BoolSetting mTeleportBack = BoolSetting("Teleport Back", "Move back to the last safe position", true);
    BoolSetting mNotify = BoolSetting("Notify", "Show a chat message when you are caught", false);

    AntiVoid() : ModuleBase<AntiVoid>("AntiVoid", "Automatically teleports you back up if you fall down more than X blocks", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mHeight, &mTeleportBack, &mNotify);
        mNames = {{Lowercase, "antivoid"},
                  {LowercaseSpaced, "anti void"},
                  {Normal, "AntiVoid"},
                  {NormalSpaced, "Anti Void"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mHeight.mValue)); }

private:
    bool mHasSafe = false;
    glm::vec3 mSafePos = glm::vec3(0.f);
    uint64_t mLastCatch = 0;
};
