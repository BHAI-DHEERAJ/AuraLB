#pragma once
// NoFriends - stops the client from treating anyone as a friend.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class NoFriends : public ModuleBase<NoFriends>
{
public:
    NoFriends() : ModuleBase<NoFriends>("NoFriends", "Ignores friend list check", ModuleCategory::Player, 0, false)
    {
        mNames = {{Lowercase, "nofriends"},
                  {LowercaseSpaced, "no friends"},
                  {Normal, "NoFriends"},
                  {NormalSpaced, "No Friends"}};
    }

    void onEnable() override;
    void onDisable() override;

    // True while every name should be treated as an enemy.
    static bool isActive();
};
