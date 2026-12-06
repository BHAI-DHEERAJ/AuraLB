#pragma once
// Killaura - Horion's killaura, with its exact switches.
//
// Horion's Killaura.cpp registers: MultiAura, MobAura, range (2-20), delay
// (0-20 ticks), hurttime, AutoWeapon, Rotations, Silent Rotations. The behaviour
// follows the same target filter, the same rotation handling and the same
// per-tick delay counter.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Actor;

class KillAura : public ModuleBase<KillAura>
{
public:
    BoolSetting mMultiAura = BoolSetting("MultiAura", "Attack every target in range", false);
    BoolSetting mMobAura = BoolSetting("MobAura", "Also attack mobs, not only players", false);
    NumberSetting mRange = NumberSetting("Range", "Attack range", 6.f, 2.f, 20.f, 0.1f);
    NumberSetting mDelay = NumberSetting("Delay", "Ticks between attacks", 2.f, 0.f, 20.f, 1.f);
    BoolSetting mHurtTime = BoolSetting("HurtTime", "Only attack when the target is not hurt", true);
    BoolSetting mAutoWeapon = BoolSetting("AutoWeapon", "Switch to the best weapon in the hotbar", false);
    BoolSetting mRotations = BoolSetting("Rotations", "Rotate towards the target", true);
    BoolSetting mSilentRotations = BoolSetting("Silent Rotations", "Rotate the packet, not the view", false);

    KillAura()
        : ModuleBase<KillAura>("Killaura", "Attacks entities around you automatically", ModuleCategory::Combat, 'P',
                               false)
    {
        addSettings(&mMultiAura, &mMobAura, &mRange, &mDelay, &mHurtTime, &mAutoWeapon, &mRotations,
                    &mSilentRotations);
        mNames = {{Lowercase, "killaura"},
                  {LowercaseSpaced, "kill aura"},
                  {Normal, "Killaura"},
                  {NormalSpaced, "Kill Aura"},
                  {Lowercase, "killaura"},
                  {Normal, "KillAura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);
    void onPacketOut(class PacketOutEvent& event);

    // Targets this module would attack, in Horion's order (closest first).
    static std::vector<class Actor*> gatherTargets(class Actor* self);

    std::string getSettingDisplay() override
    {
        return std::string(mMultiAura.mValue ? "multi" : "single") + " / " + std::to_string(static_cast<int>(mRange.mValue)) + "m";
    }

private:
    bool isValid(Actor* self, Actor* target) const;
    void faceTarget(Actor* self, Actor* target);
    void findWeapon(Actor* self);

    std::vector<Actor*> mTargets;
    int mDelayCounter = 0;
    glm::vec2 mSilentAngle{};
    bool mHasSilent = false;
};
