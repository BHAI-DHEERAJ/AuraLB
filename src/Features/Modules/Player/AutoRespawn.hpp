#pragma once
// AutoRespawn - respawns as soon as the death screen appears.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AutoRespawn : public ModuleBase<AutoRespawn>
{
public:
    BoolSetting mNotify = BoolSetting("Notify", "Show a chat message on respawn", true);

    AutoRespawn() : ModuleBase<AutoRespawn>("AutoRespawn", "Respawns automatically", ModuleCategory::Player, 0, false)
    {
        addSettings(&mNotify);
        mNames = {{Lowercase, "autorespawn"},
                  {LowercaseSpaced, "auto respawn"},
                  {Normal, "AutoRespawn"},
                  {NormalSpaced, "Auto Respawn"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return "auto"; }
};
