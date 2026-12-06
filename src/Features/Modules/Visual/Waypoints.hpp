#pragma once
// Waypoints - user defined coordinates shown as holograms, Horion's module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <map>
#include <string>

class Waypoints : public ModuleBase<Waypoints>
{
public:
    struct Waypoint
    {
        glm::vec3 mPos;
        int mDimension = 0;
    };

    NumberSetting mSize = NumberSetting("Size", "Text size", 0.6f, 0.3f, 1.6f, 0.05f);
    BoolSetting mInterdimensional = BoolSetting("Interdimensional", "Show waypoints from other dimensions", true);
    BoolSetting mShowCoordinates = BoolSetting("Show Coordinates", "Also print the coordinates", false);

    Waypoints() : ModuleBase<Waypoints>("Waypoints", "Shows holograms for user-defined coordinates",
                                        ModuleCategory::Visual, 0, false)
    {
        addSettings(&mSize, &mInterdimensional, &mShowCoordinates);
        mNames = {{Lowercase, "waypoints"},
                  {LowercaseSpaced, "way points"},
                  {Normal, "Waypoints"},
                  {NormalSpaced, "Way Points"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    bool add(const std::string& name, const glm::vec3& pos, int dimension);
    bool remove(const std::string& name);
    [[nodiscard]] std::map<std::string, Waypoint>& getWaypoints() { return mWaypoints; }

    std::string getSettingDisplay() override { return std::to_string(mWaypoints.size()) + " points"; }

private:
    std::map<std::string, Waypoint> mWaypoints;
};
