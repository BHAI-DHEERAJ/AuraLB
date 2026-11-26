//
// AuraLB - theme command
//

#include "ThemeCommand.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Modules/Visual/Interface.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>

#include "spdlog/spdlog.h"

void ThemeCommand::execute(const std::vector<std::string>& args)
{
    auto daInterface = gFeatureManager->mModuleManager->getModule<Interface>();
    if (!daInterface)
    {
        ChatUtils::displayClientMessage("§cThe interface module is not available.");
        return;
    }

    // Without an argument we list the available themes.
    if (args.size() < 2)
    {
        std::string available;
        for (const auto& label : daInterface->mMode.mValues)
        {
            if (!available.empty()) available += "§7, §a";
            available += "§a" + label;
        }

        ChatUtils::displayClientMessage("§6AuraLB themes: §7" + available);
        ChatUtils::displayClientMessage("§7Use §6.theme <name>§7 to switch.");
        return;
    }

    const std::string requested = args[1];
    const auto& values = daInterface->mMode.mValues;

    for (size_t i = 0; i < values.size(); i++)
    {
        if (StringUtils::equalsIgnoreCase(values[i], requested))
        {
            daInterface->mMode.setValue(static_cast<Interface::ColorTheme>(i));
            ChatUtils::displayClientMessage("§aTheme set to §6" + values[i] + "§a.");
            return;
        }
    }

    ChatUtils::displayClientMessage("§cUnknown theme §6" + requested + "§c.");
    ChatUtils::displayClientMessage("§7Use §6.theme§7 to see the available themes.");
}

std::vector<std::string> ThemeCommand::getAliases() const
{
    return { "theme", "themes" };
}

std::string ThemeCommand::getDescription() const
{
    return "Switches the AuraLB interface theme";
}

std::string ThemeCommand::getUsage() const
{
    return "Usage: .theme [name]";
}
