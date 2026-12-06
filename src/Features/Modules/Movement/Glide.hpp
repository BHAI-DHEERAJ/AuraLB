#pragma once
// Glide - slows down your fall so you drift like a feather.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Glide : public ModuleBase<Glide>
{
public:
    NumberSetting mFallSpeed = NumberSetting("Fall Speed", "Vertical speed while gliding", 0.06f, 0.f, 0.4f, 0.01f);
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed while gliding", 0.32f, 0.f, 1.f, 0.01f);
    BoolSetting mOnlyWhileSneaking = BoolSetting("Only While Sneaking", "Only glide while the sneak key is held", false);

    Glide() : ModuleBase<Glide>("Glide", "Glide slowly to the ground", ModuleCategory::Movement, 0, false)
    {
        addSettings(&mFallSpeed, &mSpeed, &mOnlyWhileSneaking);
        mNames = {{Lowercase, "glide"},
                  {LowercaseSpaced, "glide"},
                  {Normal, "Glide"},
                  {NormalSpaced, "Glide"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mFallSpeed.mValue).substr(0, 4); }
};
