//
// Created by vastrakai on 7/2/2024.
//

#include "ConfigManager.hpp"

#include <fstream>
#include <Features/FeatureManager.hpp>
#include <Utils/FileUtils.hpp>
#include <nlohmann/json.hpp>
#include <Utils/MiscUtils/NotifyUtils.hpp>

#include "spdlog/spdlog.h"

std::string ConfigManager::getConfigPath()
{
    return FileUtils::getAuraLBDir() + "Configs\\";
}

bool ConfigManager::configExists(const std::string& name)
{
    return FileUtils::fileExists(getConfigPath() + name + ".json");
}

void ConfigManager::loadConfig(const std::string& name)
{
    std::ifstream file(getConfigPath() + name + ".json");
    nlohmann::json j;

    // The parse is inside of the try block, a broken file on disk throws a
    // parse_error and an exception that is not caught crashes the client.
    try
    {
        file >> j;
        file.close();

        gFeatureManager->mModuleManager->deserialize(j);
    }
    catch (const std::exception& e)
    {
        spdlog::error("Error loading the config '{}': {}", name, e.what());
        NotifyUtils::notify("Failed to load the config " + name + "!", 3.f, Notification::Type::Error);
        return;
    }

    LastLoadedConfig = name;

    spdlog::info("Loaded config " + name + " successfully.");
    NotifyUtils::notify("Loaded config " + name + "!", 3.f, Notification::Type::Info);
}

void ConfigManager::saveConfig(const std::string& name)
{
    nlohmann::json j = gFeatureManager->mModuleManager->serialize();

    std::ofstream file(getConfigPath() + name + ".json");
    file << j.dump(4);
    file.close();

    LastLoadedConfig = name;

    spdlog::info("Config saved successfully.");
    NotifyUtils::notify("Saved config as " + name + ".", 3.f, Notification::Type::Info);

}
