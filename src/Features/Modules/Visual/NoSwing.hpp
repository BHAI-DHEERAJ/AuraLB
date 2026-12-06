#pragma once
// NoSwing - hides your own swing animation.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoSwing : public ModuleBase<NoSwing>
{
public:
    BoolSetting mClientSide = BoolSetting("Client Side", "Only hide the animation locally", false);

    NoSwing() : ModuleBase<NoSwing>("NoSwing", "Removes your hand swing animation", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mClientSide);
        mNames = {{Lowercase, "noswing"},
                  {LowercaseSpaced, "no swing"},
                  {Normal, "NoSwing"},
                  {NormalSpaced, "No Swing"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketOut(class PacketOutEvent& event);

    std::string getSettingDisplay() override { return mClientSide.mValue ? "client" : "both"; }
};
