#pragma once
// KillAura - attacks players around you automatically.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Actor;

class KillAura : public ModuleBase<KillAura>
{
public:
    enum class TargetMode
    {
        Single,
        Switch,
        Multi
    };

    EnumSettingT<TargetMode> mMode = EnumSettingT<TargetMode>("Mode", "How many targets are attacked", TargetMode::Single,
                                                              "Single", "Switch", "Multi");
    NumberSetting mRange = NumberSetting("Range", "Maximum distance to attack a target from", 6.f, 2.f, 9999.f, 0.1f);
    NumberSetting mAPS = NumberSetting("APS", "Attacks per second", 10.f, 1.f, 20.f, 0.5f);
    BoolSetting mPlayersOnly = BoolSetting("Players Only", "Only attack players, not mobs", true);
    BoolSetting mThroughWalls = BoolSetting("Through Walls", "Attack targets you cannot see", false);
    BoolSetting mSwing = BoolSetting("Swing", "Play the swing animation on every attack", true);
    BoolSetting mFaceTarget = BoolSetting("Face Target", "Rotate towards the target on the client", true);
    BoolSetting mVisuals = BoolSetting("Target Visuals", "Draw a marker on the current target", true);
    BoolSetting mNotify = BoolSetting("Notify", "Show a chat message when the target changes", false);

    KillAura() : ModuleBase<KillAura>("KillAura", "Attacks entities around you automatically", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mMode, &mRange, &mAPS, &mPlayersOnly, &mThroughWalls, &mSwing, &mFaceTarget, &mVisuals, &mNotify);
        mNames = {
            {Lowercase, "killaura"}, {LowercaseSpaced, "kill aura"}, {Normal, "KillAura"}, {NormalSpaced, "Kill Aura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return mMode.mValues[mMode.as<int>()] + " / " + std::to_string(static_cast<int>(mAPS.mValue)) + " aps"; }

private:
    Actor* findTarget(Actor* localPlayer);
    void attack(Actor* localPlayer, Actor* target);

    Actor* mTarget = nullptr;
    Actor* mLastTarget = nullptr;
    uint64_t mLastAttack = 0;
};
