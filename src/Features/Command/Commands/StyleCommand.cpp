#include "StyleCommand.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/GUI/ClickGui.hpp>
#include <AuraLB.hpp>
#include <Features/Configs/PreferenceManager.hpp>

#include <algorithm>
#include <Utils/GameUtils/ChatUtils.hpp>

void StyleCommand::execute(const std::vector<std::string>& args)
{
    if (args.size() < 2)
    {
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Usage: " + getUsage());
        return;
    }

    std::string style = args[1];
    std::transform(style.begin(), style.end(), style.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    int index = -1;
    if (style == "dropdown" || style == "solstice" || style == "modern" || style == "0") index = 0;
    else if (style == "horion" || style == "list" || style == "tab" || style == "1") index = 1;

    if (index < 0)
    {
        ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Unknown style. Use §fdropdown§7 or §fhorion§7.");
        return;
    }

    ClickGui::setStyleFromIndex(index);
    if (AuraLB::Prefs)
    {
        AuraLB::Prefs->mClickGuiStyle = index;
        PreferenceManager::save(AuraLB::Prefs);
    }

    ChatUtils::displayClientMessage("§b[§dAuraLB§b] §7Menu style: §f" + std::string(ClickGui::styleName(index)));
}
