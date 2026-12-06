#pragma once
// AntiBot - filters the fake players servers spawn to bait auras and esp.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AntiBot : public ModuleBase<AntiBot>
{
public:
    BoolSetting mHitboxCheck = BoolSetting("Hitbox Check", "Ignore entities with a vanilla hitbox", true);
    BoolSetting mInvisibleCheck = BoolSetting("Invisible Check", "Ignore invisible entities", true);
    BoolSetting mEntityIdCheck = BoolSetting("EntityID Check", "Ignore entities with a bogus id", true);
    BoolSetting mOtherCheck = BoolSetting("Other Check", "Ignore entities with no health", true);
    BoolSetting mExtraCheck = BoolSetting("Extra Check", "Ignore entities that never moved", false);

    AntiBot() : ModuleBase<AntiBot>("AntiBot", "Enable this module to filter bots!", ModuleCategory::Player, 0, false)
    {
        addSettings(&mHitboxCheck, &mInvisibleCheck, &mEntityIdCheck, &mOtherCheck, &mExtraCheck);
        mNames = {{Lowercase, "antibot"},
                  {LowercaseSpaced, "anti bot"},
                  {Normal, "AntiBot"},
                  {NormalSpaced, "Anti Bot"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    // True when this actor should be ignored by combat and visuals.
    static bool isBot(class Actor* actor);
};
