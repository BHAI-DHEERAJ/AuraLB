#pragma once
// Velocity - reduces or cancels the knockback you take.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Velocity : public ModuleBase<Velocity>
{
public:
    // Horion names these "Linear Modifier" and "Height Modifier", both 0-1
    NumberSetting mHorizontal = NumberSetting("Linear Modifier", "Percentage of horizontal knockback kept", 0.f, 0.f,
                                              100.f, 1.f);
    NumberSetting mVertical = NumberSetting("Height Modifier", "Percentage of vertical knockback kept", 0.f, 0.f, 100.f,
                                            1.f);
    BoolSetting mOnlyCombat = BoolSetting("Only Combat", "Only modify knockback from hits", true);
    BoolSetting mNotify = BoolSetting("Debug", "Log every knockback that was modified", false);

    Velocity() : ModuleBase<Velocity>("Velocity", "Don't ever take knockback again", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mHorizontal, &mVertical, &mOnlyCombat, &mNotify);
        mNames = {{Lowercase, "velocity"},
                  {LowercaseSpaced, "velocity"},
                  {Normal, "Velocity"},
                  {NormalSpaced, "Velocity"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketIn(class PacketInEvent& event);
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override
    {
        return std::to_string(static_cast<int>(mHorizontal.mValue)) + "% / " + std::to_string(static_cast<int>(mVertical.mValue)) + "%";
    }

private:
    uint64_t mLastHit = 0;
};
