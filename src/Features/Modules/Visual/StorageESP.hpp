#pragma once
// StorageESP - draws every container around you through walls (Horion's module
// of the same name, also reachable as "chestesp").

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <map>
#include <string>
#include <vector>

#include <Utils/Structs.hpp>

class StorageESP : public ModuleBase<StorageESP>
{
public:
    enum class Category : int
    {
        Chest,       // chest, trapped chest, barrel, hopper, dropper ...
        EnderChest,
        Shulker,
        Furnace,     // furnace, blast furnace, smoker, campfire
        Spawner,
        Other,
    };

    NumberSetting mRadius = NumberSetting("Radius", "Block radius to scan", 9999.f, 4.f, 9999.f, 1.f);
    BoolSetting mFill = BoolSetting("Fill", "Fill the boxes instead of only outlining them", true);
    BoolSetting mTracers = BoolSetting("Tracers", "Draw a line to every container", false);
    BoolSetting mShowEmpty = BoolSetting("Show Empty", "Also show containers that are probably empty", true);

    // per type switches, the same split Horion's storage esp makes
    BoolSetting mChests = BoolSetting("Chests", "Chests, trapped chests, barrels, hoppers", true);
    BoolSetting mEnderChests = BoolSetting("Ender Chests", "Ender chests", true);
    BoolSetting mShulkers = BoolSetting("Shulkers", "All shulker boxes", true);
    BoolSetting mFurnaces = BoolSetting("Furnaces", "Furnaces, blast furnaces, smokers", true);
    BoolSetting mSpawners = BoolSetting("Spawners", "Mob spawners", false);

    BoolSetting mDistanceFade = BoolSetting("Distance Fade", "Fade the box out with distance", true);

    StorageESP() : ModuleBase<StorageESP>("StorageESP", "ESP for storage blocks", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mRadius, &mFill, &mTracers, &mShowEmpty, &mChests, &mEnderChests, &mShulkers, &mFurnaces,
                    &mSpawners, &mDistanceFade);
        mNames = {{Lowercase, "storageesp"},
                  {LowercaseSpaced, "storage esp"},
                  {Normal, "StorageESP"},
                  {NormalSpaced, "Storage ESP"},
                  {Lowercase, "chestesp"},
                  {LowercaseSpaced, "chest esp"},
                  {Normal, "ChestESP"},
                  {NormalSpaced, "Chest ESP"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return std::to_string(static_cast<int>(mRadius.mValue)) + " blocks"; }

private:
    struct Container
    {
        glm::ivec3 mPos;
        std::string mName;
        Category mCategory;
    };

    void scan();
    bool wants(const std::string& name, Category& out) const;

    std::vector<Container> mContainers;
    uint64_t mLastScan = 0;
};
