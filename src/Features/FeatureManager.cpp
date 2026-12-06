//
// Created by vastrakai on 6/28/2024.
//

#include "FeatureManager.hpp"

#include "Command/CommandManager.hpp"
#include "Modules/ModuleManager.hpp"
#include <AuraLB.hpp>
#include <Features/GUI/ClickGui.hpp>
#include <Features/GUI/Notifier.hpp>

void FeatureManager::init()
{
    spdlog::info("initializing FeatureManager");

    spdlog::info("initializing event dispatcher");
    mDispatcher = std::make_unique<nes::event_dispatcher>();
    spdlog::info("Successfully created event dispatcher");

    spdlog::info("initializing ModuleManager");
    mModuleManager = std::make_shared<ModuleManager>();
    mModuleManager->init();
    spdlog::info("Successfully initialized " + std::to_string(mModuleManager->mModules.size()) + " modules");

    spdlog::info("initializing ClickGui");
    // the menu key comes from the preferences, INSERT unless it was changed
    if (AuraLB::Prefs && AuraLB::Prefs->mClickGuiKey != 0) ClickGui::gSettings.mKey = AuraLB::Prefs->mClickGuiKey;
    if (AuraLB::Prefs) ClickGui::setStyleFromIndex(AuraLB::Prefs->mClickGuiStyle);
    ClickGui::init();
    Notifier::init();

    spdlog::info("initializing CommandManager");
    mCommandManager = std::make_shared<CommandManager>();
    mCommandManager->init();
    spdlog::info("Successfully initialized " + std::to_string(mCommandManager->mCommands.size()) + " commands");

//    spdlog::info("initializing ScriptManager");
//    mScriptManager = std::make_shared<ScriptManager>();
//    spdlog::info("Successfully initialized ScriptManager");

    spdlog::info("FeatureManager initialized");
}

void FeatureManager::shutdown()
{
    spdlog::info("shutting down FeatureManager");

    spdlog::info("shutting down ClickGui");
    ClickGui::shutdown();
    Notifier::shutdown();

    spdlog::info("shutting down CommandManager");
    mCommandManager->shutdown();

    spdlog::info("shutting down ModuleManager");
    mModuleManager->shutdown();

    spdlog::info("shutting down event dispatcher");
    mDispatcher.reset();
}