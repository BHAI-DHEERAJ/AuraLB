#pragma once
// StashFinder - scans the blocks around you and highlights storage blocks.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <map>
#include <string>
#include <vector>

#include <Utils/Structs.hpp>

class StashFinder : public ModuleBase<StashFinder>
{
public:
    enum class Target
    {
        Chests,
        Ores,
        Spawners,
        All
    };

    EnumSettingT<Target> mTarget =
        EnumSettingT<Target>("Target", "What to look for", Target::Chests, "Chests", "Ores", "Spawners", "All");
    NumberSetting mRadius = NumberSetting("Radius", "Block radius to scan", 9999.f, 4.f, 9999.f, 1.f);
    BoolSetting mTracers = BoolSetting("Tracers", "Draw a line to every block found", true);
    BoolSetting mNotify = BoolSetting("Notify", "Print a summary to chat when a new stash is found", true);

    StashFinder() : ModuleBase<StashFinder>("StashFinder", "Finds chests and ores around you", ModuleCategory::World, 0,
                                            false)
    {
        addSettings(&mTarget, &mRadius, &mTracers, &mNotify);
        mNames = {{Lowercase, "stashfinder"},
                  {LowercaseSpaced, "stash finder"},
                  {Normal, "StashFinder"},
                  {NormalSpaced, "Stash Finder"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return mTarget.mValues[mTarget.as<int>()]; }

private:
    struct Found
    {
        glm::ivec3 mPos;
        std::string mName;
    };

    void scan();
    bool matches(const std::string& blockName) const;

    std::vector<Found> mFound;
    uint64_t mLastScan = 0;
    std::map<std::string, uint64_t> mNotified;
};
