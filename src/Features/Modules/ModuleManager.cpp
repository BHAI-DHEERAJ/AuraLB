//
// Created by vastrakai on 6/28/2024.
//

#include <Features/Modules/ModuleManager.hpp>
#include <Features/Events/ClientTickEvent.hpp>

#include "Combat/Aimbot.hpp"
#include "Combat/AutoArmor.hpp"
#include "Combat/BowAimbot.hpp"
#include "Combat/CrystalAura.hpp"
#include "Combat/InfiniteAura.hpp"
#include "Combat/Teams.hpp"
#include "Combat/AutoClicker.hpp"
#include "Combat/Criticals.hpp"
#include "Combat/Hitbox.hpp"
#include "Combat/KillAura.hpp"
#include "Combat/Reach.hpp"
#include "Combat/TriggerBot.hpp"

#include "Movement/AirJump.hpp"
#include "Movement/AirStuck.hpp"
#include "Movement/AutoSprint.hpp"
#include "Movement/CubeGlide.hpp"
#include "Movement/Jetpack.hpp"
#include "Movement/NoSlowDown.hpp"
#include "Movement/AirSwim.hpp"
#include "Movement/AntiVoid.hpp"
#include "Movement/Blink.hpp"
#include "Movement/Bhop.hpp"
#include "Movement/Fly.hpp"
#include "Movement/EntityFly.hpp"
#include "Movement/Freecam.hpp"
#include "Movement/Freelook.hpp"
#include "Movement/Glide.hpp"
#include "Movement/HighJump.hpp"
#include "Movement/Jesus.hpp"
#include "Movement/NoFall.hpp"
#include "Movement/NoWeb.hpp"
#include "Movement/Phase.hpp"
#include "Movement/Spider.hpp"
#include "Movement/Teleport.hpp"
#include "Movement/Timer.hpp"
#include "Movement/Speed.hpp"
#include "Movement/Sprint.hpp"
#include "Movement/Step.hpp"
#include "Movement/Velocity.hpp"

#include "Player/AntiBot.hpp"
#include "Player/AutoEat.hpp"
#include "Player/MidClick.hpp"
#include "Player/StackableItem.hpp"
#include "Player/AutoGapple.hpp"
#include "Player/AutoRespawn.hpp"
#include "Player/AutoSneak.hpp"
#include "Player/AutoTotem.hpp"
#include "Player/ChestStealer.hpp"
#include "Player/FastEat.hpp"
#include "Player/InventoryMove.hpp"
#include "Player/NoPacket.hpp"
#include "Player/NoHurtcam.hpp"
#include "Player/NoSlow.hpp"

#include "Visual/ESP.hpp"
#include "Visual/FullBright.hpp"
#include "Visual/Compass.hpp"
#include "Visual/ExtendedBlockReach.hpp"
#include "Visual/Hud.hpp"
#include "Visual/Nametags.hpp"
#include "Visual/NightMode.hpp"
#include "Visual/NoSwing.hpp"
#include "Visual/Radar.hpp"
#include "Visual/Waypoints.hpp"
#include "Visual/RainbowSky.hpp"
#include "Visual/Zoom.hpp"
#include "Visual/RespawnAnchorESP.hpp"
#include "Visual/StorageESP.hpp"
#include "Visual/Tracers.hpp"
#include "Visual/Watermark.hpp"
#include "Visual/TimeChanger.hpp"
#include "Visual/ViewModel.hpp"
#include "Visual/Xray.hpp"

#include "World/AutoSplash.hpp"
#include "World/ChestAura.hpp"
#include "World/Fucker.hpp"
#include "World/FastLadder.hpp"
#include "World/FastPlace.hpp"
#include "World/InstantPlace.hpp"
#include "World/InstaBreak.hpp"
#include "World/Nuker.hpp"
#include "World/Scaffold.hpp"
#include "World/StashFinder.hpp"
#include "World/Tower.hpp"

#include "Misc/AntiAFK.hpp"
#include "Misc/AntiImmobile.hpp"
#include "Misc/Crasher.hpp"
#include "Misc/Godmode.hpp"
#include "Misc/AutoTool.hpp"
#include "Misc/EditionFaker.hpp"
#include "Misc/InventoryCleaner.hpp"
#include "Misc/NoFriends.hpp"
#include "Misc/NoPaintingCrash.hpp"
#include "Misc/VanillaPlus.hpp"
#include "Misc/ChatSuffix.hpp"
#include "Misc/ClickGuiMod.hpp"
#include "Misc/Derp.hpp"
#include "Misc/FakeLag.hpp"
#include "Misc/PacketLogger.hpp"
#include "Misc/Spammer.hpp"
#include "Misc/Twerk.hpp"

#include "spdlog/spdlog.h"

void ModuleManager::init()
{
	//
	// Registering a module makes it available to the click gui, the command
	// system and the config system. The order here is the order the modules
	// appear in the gui.
	//
	auto add = [this](const std::shared_ptr<Module>& module)
	{
		if (!module) return;
		mModules.emplace_back(module);
	};

	// Combat
	add(std::make_shared<KillAura>());
	add(std::make_shared<Aimbot>());
	add(std::make_shared<Reach>());
	add(std::make_shared<AutoClicker>());
	add(std::make_shared<TriggerBot>());
	add(std::make_shared<Criticals>());
	add(std::make_shared<AutoArmor>());
	add(std::make_shared<Hitbox>());
	add(std::make_shared<BowAimbot>());
	add(std::make_shared<CrystalAura>());
	add(std::make_shared<InfiniteAura>());
	add(std::make_shared<Teams>());

	// Movement
	add(std::make_shared<Fly>());
	add(std::make_shared<AirJump>());
	add(std::make_shared<Bhop>());
	add(std::make_shared<HighJump>());
	add(std::make_shared<Speed>());
	add(std::make_shared<Sprint>());
	add(std::make_shared<Step>());
	add(std::make_shared<NoFall>());
	add(std::make_shared<Velocity>());
	add(std::make_shared<Spider>());
	add(std::make_shared<NoWeb>());
	add(std::make_shared<AntiVoid>());
	add(std::make_shared<Blink>());
	add(std::make_shared<Glide>());
	add(std::make_shared<Jesus>());
	add(std::make_shared<Phase>());
	add(std::make_shared<AirSwim>());
	add(std::make_shared<Teleport>());
	add(std::make_shared<Timer>());
	add(std::make_shared<Freecam>());
	add(std::make_shared<EntityFly>());
	add(std::make_shared<Freelook>());
	add(std::make_shared<AirStuck>());
	add(std::make_shared<AutoSprint>());
	add(std::make_shared<CubeGlide>());
	add(std::make_shared<Jetpack>());
	add(std::make_shared<NoSlowDown>());

	// Player
	add(std::make_shared<AutoEat>());
	add(std::make_shared<NoSlow>());
	add(std::make_shared<NoHurtcam>());
	add(std::make_shared<AutoRespawn>());
	add(std::make_shared<AutoGapple>());
	add(std::make_shared<AutoTotem>());
	add(std::make_shared<AutoSneak>());
	add(std::make_shared<ChestStealer>());
	add(std::make_shared<InventoryMove>());
	add(std::make_shared<FastEat>());
	add(std::make_shared<NoPacket>());
	add(std::make_shared<AntiBot>());
	add(std::make_shared<InventoryCleaner>());
	add(std::make_shared<MidClick>());
	add(std::make_shared<StackableItem>());

	// Visual
	add(std::make_shared<ESP>());
	add(std::make_shared<Tracers>());
	add(std::make_shared<FullBright>());
	add(std::make_shared<Nametags>());
	add(std::make_shared<StorageESP>());
	add(std::make_shared<RespawnAnchorESP>());
	add(std::make_shared<Watermark>());
	add(std::make_shared<Hud>());
	add(std::make_shared<Radar>());
	add(std::make_shared<Xray>());
	add(std::make_shared<NoSwing>());
	add(std::make_shared<ViewModel>());
	add(std::make_shared<NightMode>());
	add(std::make_shared<TimeChanger>());
	add(std::make_shared<Compass>());
	add(std::make_shared<ExtendedBlockReach>());
	add(std::make_shared<RainbowSky>());
	add(std::make_shared<Waypoints>());
	add(std::make_shared<Zoom>());

	// World
	add(std::make_shared<Scaffold>());
	add(std::make_shared<Nuker>());
	add(std::make_shared<StashFinder>());
	add(std::make_shared<Tower>());
	add(std::make_shared<InstaBreak>());
	add(std::make_shared<FastPlace>());
	add(std::make_shared<InstantPlace>());
	add(std::make_shared<ChestAura>());
	add(std::make_shared<AutoSplash>());
	add(std::make_shared<FastLadder>());
	add(std::make_shared<Fucker>());

	// Misc
	add(std::make_shared<AutoTool>());
	add(std::make_shared<ChatSuffix>());
	add(std::make_shared<FakeLag>());
	add(std::make_shared<Spammer>());
	add(std::make_shared<AntiAFK>());
	add(std::make_shared<Twerk>());
	add(std::make_shared<Derp>());
	add(std::make_shared<PacketLogger>());
	add(std::make_shared<ClickGuiMod>());
	add(std::make_shared<AntiImmobile>());
	add(std::make_shared<EditionFaker>());
	add(std::make_shared<NoFriends>());
	add(std::make_shared<Crasher>());
	add(std::make_shared<Godmode>());
	add(std::make_shared<NoPaintingCrash>());
	add(std::make_shared<VanillaPlus>());

	for (auto& module : mModules)
	{
		try
		{
			module->onInit();
		}
		catch (const std::exception& e)
		{
			spdlog::error("Failed to initialize module {}: {}", module->mName, e.what());
		}
		catch (const nlohmann::json::exception& e)
		{
			spdlog::error("Failed to initialize module {}: {}", module->mName, e.what());
		}
		catch (...)
		{
			spdlog::error("Failed to initialize module {}: unknown", module->mName);
		}
	}
}

void ModuleManager::shutdown()
{
	for (auto& module : mModules)
	{
		if (module->mEnabled)
		{
			module->mEnabled = false;
			module->onDisable();
		}
	}

	mModules.clear();
}

void ModuleManager::registerModule(const std::shared_ptr<Module>& module)
{
	mModules.push_back(module);
}

std::vector<std::shared_ptr<Module>>& ModuleManager::getModules()
{
	return mModules;
}

Module* ModuleManager::getModule(const std::string& name) const
{
	for (const auto& module : mModules)
	{
		if (StringUtils::equalsIgnoreCase(module->mName, name))
		{
			return module.get();
		}
	}
	return nullptr;
}

void ModuleManager::removeModule(const std::string& name)
{
	for (auto it = mModules.begin(); it != mModules.end(); ++it)
	{
		if (StringUtils::equalsIgnoreCase((*it)->mName, name))
		{
			mModules.erase(it);
			return;
		}
	}
}

std::vector<std::shared_ptr<Module>>& ModuleManager::getModulesInCategory(int catId)
{
	static std::unordered_map<int, std::vector<std::shared_ptr<Module>>> categoryMap = {};
	if (categoryMap.contains(catId))
	{
		return categoryMap[catId];
	}

	// Cache category
	std::vector<std::shared_ptr<Module>> modules;
	for (const auto& module : mModules)
	{
		if (static_cast<int>(module->mCategory) == catId && !module->mHidden)
		{
			modules.push_back(module);
		}
	}

	categoryMap[catId] = modules;
	return categoryMap[catId];
}

std::unordered_map<std::string, std::shared_ptr<Module>> ModuleManager::getModuleCategoryMap()
{
	static std::unordered_map<std::string, std::shared_ptr<Module>> map;

	if (!map.empty())
	{
		return map;
	}

	for (const auto& module : mModules)
	{
		map[module->getCategory()] = module;
	}

	return map;
}

void ModuleManager::onClientTick()
{
	for (auto& module : mModules)
	{
		try
		{
			if (module->mWantedState != module->mEnabled)
			{
				module->mEnabled = module->mWantedState;
				spdlog::trace("onClientTick: calling {} on module {}", module->mEnabled ? "onEnable" : "onDisable", module->mName);
				if (module->mEnabled)
				{
					module->onEnable();
				}
				else
				{
					module->onDisable();
				}
			}
		}
		catch (const std::exception& e)
		{
			spdlog::error("Failed to enable/disable module {}: {}", module->mName, e.what());
		}
		catch (const nlohmann::json::exception& e)
		{
			spdlog::error("Failed to enable/disable module {}: {}", module->mName, e.what());
		}
		catch (...)
		{
			spdlog::error("Failed to enable/disable module {}: unknown", module->mName);
		}
	}

	auto holder = nes::make_holder<ClientTickEvent>();
	gFeatureManager->mDispatcher->trigger(holder);
}

nlohmann::json ModuleManager::serialize() const
{
	nlohmann::json j;
	j["client"] = "AuraLB";
	j["version"] = AURALB_VERSION;
	j["modules"] = nlohmann::json::array();

	for (const auto& module : mModules)
	{
		j["modules"].push_back(module->serialize());
	}

	return j;
}

nlohmann::json ModuleManager::serializeModule(Module* module)
{
	// same as above but only for the specified module
	nlohmann::json j;
	j["client"] = "AuraLB";
	j["version"] = AURALB_VERSION;
	j["modules"] = nlohmann::json::array();

	j["modules"].push_back(module->serialize());

	return j;
}

void ModuleManager::deserialize(const nlohmann::json& j, bool showMessages)
{
	// Get the version of the config
	const std::string version = j["version"];
	std::string currentVersion = AURALB_VERSION;

	if (version != currentVersion)
	{
		spdlog::warn("Config version mismatch. Expected: {}, Got: {}", currentVersion, version);
		ChatUtils::displayClientMessage("§eWarning: The specified config is from a different version of AuraLB. §cSome settings may not be loaded§e.");
	}

	int modulesLoaded = 0;
	int settingsLoaded = 0;
	// Get names of all modules in the moduleManager
	std::vector<std::string> moduleNames;
	for (const auto& module : mModules)
	{
		moduleNames.push_back(module->mName);
	}
	for (const auto& module : j["modules"])
	{
		const std::string name = module["name"];
		std::erase(moduleNames, name);
		const bool enabled = module["enabled"];
		const int keybind = module["key"];
		//const bool hideInArraylist = module["hideInArraylist"];

		auto* mod = getModule(name);
		if (mod)
		{
			mod->mWantedState = enabled;
			mod->mKey = keybind;
			//mod->mHideInArraylist = hideInArraylist;
			// Get the settings for the module
			std::vector<std::string> settingNames;
			for (const auto& setting : mod->mSettings)
			{
				settingNames.push_back(setting->mName);
			}
			if (module.contains("settings"))
			{
				for (const auto& setting : module["settings"].items())
				{
					try
					{
						const auto& settingValue = setting.value();
						const std::string settingName = settingValue["name"];
						std::erase(settingNames, settingName);

						auto* set = mod->getSetting(settingName);
						if (set)
						{
							if (set->mType == SettingType::Bool)
							{
								auto* boolSetting = static_cast<BoolSetting*>(set);
								boolSetting->mValue = settingValue["boolValue"];

								if (settingValue.contains("key"))
								{
									boolSetting->mKey = settingValue["key"];
								}
								else
								{
									boolSetting->mKey = -1;
								}
							}
							else if (set->mType == SettingType::Number)
							{
								auto* numberSetting = static_cast<NumberSetting*>(set);
								numberSetting->mValue = settingValue["numberValue"];
							}
							else if (set->mType == SettingType::Enum)
							{
								auto* enumSetting = static_cast<EnumSetting*>(set);
								// Make sure the enum value is valid and within the bounds
								if (settingValue["enumValue"] >= 0 && settingValue["enumValue"] < enumSetting->mValues.size())
									enumSetting->mValue = settingValue["enumValue"];
								else
								{
									spdlog::warn("Invalid enum value for setting {} in module {}", settingName, name);
									if (showMessages) ChatUtils::displayClientMessage("§cInvalid enum value for setting §6" + settingName + "§c in module §6" + name + "§c.");
								}
							}
							else if (set->mType == SettingType::String)
							{
								auto* stringSetting = static_cast<StringSetting*>(set);
								stringSetting->mValue = settingValue["stringValue"];
							}
							else if (set->mType == SettingType::Color)
							{
								auto* colorSetting = static_cast<ColorSetting*>(set);
								// Get the  settingValue["colorValue"] as a float[4]
								for (int i = 0; i < 4; i++)
								{
									colorSetting->mValue[i] = settingValue["colorValue"][i];
								}
							}

							settingsLoaded++;
						}
						else
						{
							spdlog::warn("Setting {} not found for module {}", settingName, name);
							if (showMessages) ChatUtils::displayClientMessage("§cSetting §6" + settingName + "§c not found for module §6" + name + "§c.");
						}
					}
					catch (const std::exception& e)
					{
						spdlog::warn("Failed to load setting {} for module {}: {}", setting.key(), name, e.what());
						if (showMessages) ChatUtils::displayClientMessage("§cFailed to load setting §6" + setting.key() + "§c for module §6" + name + "§c.");
					}
				}

				modulesLoaded++;
			}

			// If there are any settings left, log it
			for (const auto& settingName : settingNames)
			{
				spdlog::warn("Setting {} not found for module {}, default value will be used", settingName, name);
				if (showMessages) ChatUtils::displayClientMessage("§cSetting §6" + settingName + "§c not found for module §6" + name + "§c, default value will be used.");
			}
		}
		else
		{
			spdlog::warn("Module {} not found", name);
			if (showMessages) ChatUtils::displayClientMessage("§cModule §6" + name + "§c not found.");
		}
	}

	// If there are any modules left, log it
	for (const auto& moduleName : moduleNames)
	{
		spdlog::warn("Module {} not found in config, using default settings", moduleName);
		if (showMessages) ChatUtils::displayClientMessage("§cModule §6" + moduleName + "§c not found in config, using default settings.");
	}

	spdlog::info("Loaded {} modules and {} settings from config", modulesLoaded, settingsLoaded);
}