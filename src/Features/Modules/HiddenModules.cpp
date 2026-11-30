//
// AuraLB - hidden module registry
//
// Created for the AuraLB rebrand.
//
// Modules listed here stay fully registered, tickable and bindable, they are
// simply left out of the ClickGui so the interface stays uncluttered. They can
// still be toggled with their keybind or from the command line
// (.toggle <name>).
//

#include "HiddenModules.hpp"

#include "ModuleManager.hpp"

#include <algorithm>
#include <cctype>

const std::vector<std::string>& HiddenModules::getNameList()
{
    static const std::vector<std::string> names = {
        // Movement
        "ServerSneak",
        "AirSpeed",
        "ReverseStep",
        "DamageBoost",

        // Player
        "AutoSpellBook",
        "Regen",
        "RegenRecode",
        "Surround",
        "ZipLine",
        "Nuker",
        "AutoBoombox",
        "MidclickAction",
        "Extinguisher",
        "NoRotate",
        "FastEat",
        // Superseded by SpectatorFreecam, which is a real spectator
        // camera that the server cannot see.
        "Freecam",

        // Misc
        "ToggleSounds",
        "KickSounds",
        "AutoQueue",
        "AntiCheatDetector",
        "Friends",
        "NoFilter",
        "AutoMessage",
        "Killsults",
        "NetSkip",
        "AutoReport",
        "StaffAlert",
        "AutoCosmetic",
        "AutoAccept",
        "PartySpammer",
        "IRC",
        "AutoLootbox",
        "AutoDodge",
        "AutoSnipe",
        "AutoVote",
        "CostumeSpammer",
        "TestModule",

        // Visual
        "AutoScale",
        "Interface",
        "LevelInfo",
        "MotionBlur",
        "Animations",
        "RobloxCamera",
        "SessionInfo",
        "ChinaHat",
        "Glint",
        "NoDebuff",
        "JumpCircles",
        "ItemPhysics",
        "CustomChat",
        "UpdateForm",
        "HudEditor",
    };
    return names;
}

const std::unordered_set<std::string>& HiddenModules::getHiddenNames()
{
    static const std::unordered_set<std::string> names = [] {
        std::unordered_set<std::string> set;
        for (const auto& name : getNameList())
        {
            set.insert(name);
        }
        return set;
    }();
    return names;
}

void HiddenModules::apply(ModuleManager& manager)
{
    const auto& hidden = getHiddenNames();

    for (const auto& module : manager.getModules())
    {
        if (!module) continue;

        if (hidden.contains(module->mName))
        {
            module->setHidden(true);
            continue;
        }

        // Also match against the display names (the lower/normal/spaced
        // variants) so a module that is registered under a different casing
        // still gets hidden.
        bool matched = false;
        for (const auto& displayName : module->mNames)
        {
            if (hidden.contains(displayName.second))
            {
                matched = true;
                break;
            }
        }

        if (matched)
        {
            module->setHidden(true);
        }
    }
}
