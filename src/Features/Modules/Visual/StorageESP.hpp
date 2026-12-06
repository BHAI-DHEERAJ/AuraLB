#pragma once
// StorageESP - draws every container around you, even through walls.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <map>
#include <string>
#include <vector>

#include <Utils/Structs.hpp>

class StorageESP : public ModuleBase<StorageESP>
{
public:
    NumberSetting mRadius = NumberSetting("Radius", "Block radius to scan", 9999.f, 4.f, 9999.f, 1.f);
    BoolSetting mFill = BoolSetting("Fill", "Fill the boxes instead of only outlining them", true);
    BoolSetting mTracers = BoolSetting("Tracers", "Draw a line to every container", false);
    BoolSetting mShowEmpty = BoolSetting("Show Empty", "Also show containers that are probably empty", true);

    StorageESP() : ModuleBase<StorageESP>("StorageESP", "Highlights containers", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mRadius, &mFill, &mTracers, &mShowEmpty);
        mNames = {{Lowercase, "storageesp"},
                  {LowercaseSpaced, "storage esp"},
                  {Normal, "StorageESP"},
                  {NormalSpaced, "Storage ESP"}};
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
    };

    void scan();

    std::vector<Container> mContainers;
    uint64_t mLastScan = 0;
};
