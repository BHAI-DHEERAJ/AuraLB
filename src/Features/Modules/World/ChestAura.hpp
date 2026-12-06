#pragma once
// ChestAura - opens the chests around you, Horion's module of the same name.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <vector>

#include <Utils/Structs.hpp>

class ChestAura : public ModuleBase<ChestAura>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Radius that is checked", 4.f, 1.f, 10.f, 1.f);
    BoolSetting mEnderChests = BoolSetting("EnderChests", "Also open ender chests", false);

    ChestAura() : ModuleBase<ChestAura>("ChestAura", "Aura for opening chests", ModuleCategory::Player, 0, false)
    {
        addSettings(&mRange, &mEnderChests);
        mNames = {{Lowercase, "chestaura"},
                  {LowercaseSpaced, "chest aura"},
                  {Normal, "ChestAura"},
                  {NormalSpaced, "Chest Aura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRange.mValue)) + "m"; }

private:
    // Horion remembers which chests it has opened so it does not spam a container
    // it already has open.
    std::vector<glm::ivec3> mOpened;
};
