#pragma once
// Tower - builds a pillar straight up underneath you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <cstdint>

class Tower : public ModuleBase<Tower>
{
public:
    NumberSetting mDelay = NumberSetting("Delay", "Milliseconds between two blocks", 60.f, 0.f, 500.f, 10.f);
    BoolSetting mOnlyJumping = BoolSetting("Only While Jumping", "Only tower while the jump key is held", true);

    Tower() : ModuleBase<Tower>("Tower", "Like scaffold, but vertically and a lot faster", ModuleCategory::World, 0, false)
    {
        addSettings(&mDelay, &mOnlyJumping);
        mNames = {{Lowercase, "tower"},
                  {LowercaseSpaced, "tower"},
                  {Normal, "Tower"},
                  {NormalSpaced, "Tower"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mDelay.mValue)) + "ms"; }

private:
    uint64_t mLastPlace = 0;
    glm::ivec3 mLastPos = glm::ivec3(INT32_MIN);
};
