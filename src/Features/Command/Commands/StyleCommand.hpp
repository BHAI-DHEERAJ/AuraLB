#pragma once
//
// .style <dropdown|horion> - switches the menu look and remembers it.
//

#include <Features/Command/Command.hpp>

class StyleCommand : public Command
{
public:
    StyleCommand() : Command("style") {}

    void execute(const std::vector<std::string>& args) override;
    [[nodiscard]] std::vector<std::string> getAliases() const override { return {"gui", "menustyle"}; }
    [[nodiscard]] std::string getDescription() const override { return "Switches the menu style"; }
    [[nodiscard]] std::string getUsage() const override { return ".style <dropdown|horion>"; }
};
