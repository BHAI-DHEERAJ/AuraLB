#pragma once
// Teleport - steps you forward a set distance.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Teleport : public ModuleBase<Teleport>
{
public:
    NumberSetting mDistance = NumberSetting("Distance", "How far to teleport", 8.f, 1.f, 64.f, 1.f);
    NumberSetting mCooldown = NumberSetting("Cooldown", "Milliseconds between two teleports", 500.f, 0.f, 5000.f, 50.f);

    Teleport() : ModuleBase<Teleport>("Teleport", "Click a block to teleport to it", ModuleCategory::Misc, 0, false)
    {
        addSettings(&mDistance, &mCooldown);
        mNames = {{Lowercase, "teleport"},
                  {LowercaseSpaced, "teleport"},
                  {Normal, "Teleport"},
                  {NormalSpaced, "Teleport"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDistance.mValue)) + " blocks"; }

private:
    uint64_t mLastTeleport = 0;
};
