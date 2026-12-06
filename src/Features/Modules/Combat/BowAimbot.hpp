#pragma once
// BowAimbot - Horion's bow aimbot, with silent aim and a gravity solve.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class BowAimbot : public ModuleBase<BowAimbot>
{
public:
    BoolSetting mSilent = BoolSetting("Silent", "Only rotate the packet, not your view", true);
    BoolSetting mPredict = BoolSetting("Predict", "Lead the target with its velocity", true);
    BoolSetting mVisualize = BoolSetting("Visualize", "Draw a box on the target", false);
    NumberSetting mSmoothing = NumberSetting("Smoothing", "How quickly the aim settles", 7.f, 1.f, 20.f, 1.f);

    BowAimbot() : ModuleBase<BowAimbot>("BowAimbot", "Aimbot, but for bows", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mSilent, &mPredict, &mVisualize, &mSmoothing);
        mNames = {{Lowercase, "bowaimbot"},
                  {LowercaseSpaced, "bow aimbot"},
                  {Normal, "BowAimbot"},
                  {NormalSpaced, "Bow Aimbot"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onPacketOut(class PacketOutEvent& event);
    void onRender(class RenderEvent& event);

private:
    class Actor* findTarget(class Actor* self);
    bool isHoldingBow(class Actor* self);

    class Actor* mTarget = nullptr;
    glm::vec2 mSilentAngle{};
    bool mHasAngle = false;
};
