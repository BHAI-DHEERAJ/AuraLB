#include "WaypointCommand.hpp"

#include <algorithm>
#include <cctype>

#include <Features/FeatureManager.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <Features/Modules/Visual/Waypoints.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

namespace
{
    Waypoints* waypointModule()
    {
        return gFeatureManager && gFeatureManager->mModuleManager
                   ? gFeatureManager->mModuleManager->getModule<Waypoints>()
                   : nullptr;
    }

    std::string lowercase(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }
}

void WaypointCommand::execute(const std::vector<std::string>& args)
{
    auto* module = waypointModule();
    if (!module)
    {
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §cWaypoints module is not available.");
        return;
    }

    if (args.size() < 2)
    {
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Usage: " + getUsage());
        return;
    }

    const std::string action = lowercase(args[1]);

    if (action == "list")
    {
        if (module->getWaypoints().empty())
        {
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7No waypoints yet. Add one with §f.waypoint add home");
            return;
        }

        for (const auto& [name, waypoint] : module->getWaypoints())
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §f" + name + " §7(" +
                                            std::to_string(static_cast<int>(waypoint.mPos.x)) + ", " +
                                            std::to_string(static_cast<int>(waypoint.mPos.y)) + ", " +
                                            std::to_string(static_cast<int>(waypoint.mPos.z)) + ") §8dim " +
                                            std::to_string(waypoint.mDimension));
        return;
    }

    if (action == "clear")
    {
        module->getWaypoints().clear();
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Removed every waypoint.");
        return;
    }

    if (args.size() < 3)
    {
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Usage: " + getUsage());
        return;
    }

    // names are joined so "blue base" works without quotes
    std::string name = args[2];
    for (size_t i = 3; i < args.size(); ++i) name += " " + args[i];

    if (action == "add")
    {
        auto* ci = ClientInstance::get();
        auto* player = ci ? ci->getLocalPlayer() : nullptr;
        if (!player)
        {
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §cJoin a world first.");
            return;
        }

        if (module->add(name, *player->getPos(), 0))
        {
            if (!module->mEnabled) module->setEnabled(true);
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §aAdded waypoint §f" + name);
        }
        else
        {
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §cA waypoint named §f" + name + " §calready exists.");
        }
        return;
    }

    if (action == "remove" || action == "delete" || action == "del")
    {
        if (module->remove(name))
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §aRemoved waypoint §f" + name);
        else
            ChatUtils::displayClientMessage("§b[§dAuraLB§b] §cNo waypoint named §f" + name);
        return;
    }

    ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Usage: " + getUsage());
}
