//
// Created by vastrakai on 6/28/2024.
//

#pragma once

#include <string>
#include <vector>
#include <unordered_map>

//
// The order and the names are Horion's own: its click gui lays the categories out
// left to right in this sequence, and the tab labels are spelled the same way.
//
enum class ModuleCategory {
    Combat,
    Visual,
    Movement,
    Player,
    World,
    Misc
};

static std::vector<std::string> ModuleCategoryNames = {
    "Combat",
    "Visual",
    "Movement",
    "Player",
    "World",
    "Misc"
};

static std::unordered_map<std::string, int> ModuleCategoryMap = {
    {"Combat", static_cast<int>(ModuleCategory::Combat)},
    {"Movement", static_cast<int>(ModuleCategory::Movement)},
    {"Player", static_cast<int>(ModuleCategory::Player)},
    {"Visual", static_cast<int>(ModuleCategory::Visual)},
    {"World", static_cast<int>(ModuleCategory::World)},
    {"Misc", static_cast<int>(ModuleCategory::Misc)}
};
