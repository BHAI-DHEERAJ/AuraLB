#pragma once
//
// AuraLB - hidden module registry
//
// Modules listed here stay fully registered, tickable and bindable, they are
// simply left out of the ClickGui so the interface stays uncluttered. They can
// still be toggled with their keybind or from the command line
// (.toggle <name>).
//
// This file is intentionally data-only: it maps a module type to the name it
// is registered under, so nothing has to change in the individual modules.
//

#include <string>
#include <unordered_set>
#include <vector>

class ModuleManager;

// The set of module names that are hidden from the ClickGui.
class HiddenModules
{
public:
    // Names are matched case-insensitively against the module name.
    static const std::unordered_set<std::string>& getHiddenNames();

    // Applies the hidden flag to every registered module whose name matches.
    // Called once after all modules have been registered.
    static void apply(ModuleManager& manager);

private:
    static const std::vector<std::string>& getNameList();
};
