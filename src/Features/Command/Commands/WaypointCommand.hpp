#pragma once
//
// .waypoint add <name> | .waypoint remove <name> | .waypoint list | .waypoint clear
// Stores the waypoints the Waypoints module draws.
//

#include <Features/Command/Command.hpp>

class WaypointCommand : public Command
{
public:
    WaypointCommand() : Command("waypoint") {}

    void execute(const std::vector<std::string>& args) override;
    [[nodiscard]] std::vector<std::string> getAliases() const override { return {"wp", "way"}; }
    [[nodiscard]] std::string getDescription() const override { return "Manages waypoints"; }
    [[nodiscard]] std::string getUsage() const override
    {
        return ".waypoint <add|remove|list|clear> [name]";
    }
};
