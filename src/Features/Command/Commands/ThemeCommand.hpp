#pragma once
//
// AuraLB - theme command
//
// The Interface module is hidden from the ClickGui, so this command provides
// a quick way to switch between the AuraLB colour themes without opening
// the settings of a hidden module.
//

#include <Features/Command/Command.hpp>

class ThemeCommand : public Command {
public:
    ThemeCommand() : Command("theme") {}
    void execute(const std::vector<std::string>& args) override;
    [[nodiscard]] std::vector<std::string> getAliases() const override;
    [[nodiscard]] std::string getDescription() const override;
    [[nodiscard]] std::string getUsage() const override;
};
