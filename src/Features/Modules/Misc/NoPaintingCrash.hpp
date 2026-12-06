#pragma once
// NoPaintingCrash - drops the painting / mob spawner packet that crashes 1.20.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoPaintingCrash : public ModuleBase<NoPaintingCrash>
{
public:
    NoPaintingCrash()
        : ModuleBase<NoPaintingCrash>("NoPaintingCrash", "Fix Painting crash when using mob spawner!",
                                      ModuleCategory::Misc, 0, false)
    {
        mNames = {{Lowercase, "nopaintingcrash"},
                  {LowercaseSpaced, "no painting crash"},
                  {Normal, "NoPaintingCrash"},
                  {NormalSpaced, "No Painting Crash"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onPacketIn(class PacketInEvent& event);
};
