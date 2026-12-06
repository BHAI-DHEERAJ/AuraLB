#pragma once
// ViewModel - moves your hand model around.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class ViewModel : public ModuleBase<ViewModel>
{
public:
    NumberSetting mScale = NumberSetting("Scale", "Size of the hand model", 1.f, 0.3f, 2.f, 0.05f);
    NumberSetting mOffsetX = NumberSetting("X", "Horizontal offset", 0.f, -1.f, 1.f, 0.05f);
    NumberSetting mOffsetY = NumberSetting("Y", "Vertical offset", 0.f, -1.f, 1.f, 0.05f);
    NumberSetting mOffsetZ = NumberSetting("Z", "Depth offset", 0.f, -1.f, 1.f, 0.05f);

    ViewModel() : ModuleBase<ViewModel>("ViewModel", "Changes the position and size of your hand", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mScale, &mOffsetX, &mOffsetY, &mOffsetZ);
        mNames = {{Lowercase, "viewmodel"},
                  {LowercaseSpaced, "view model"},
                  {Normal, "ViewModel"},
                  {NormalSpaced, "View Model"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onItemRenderer(class ItemRendererEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mScale.mValue).substr(0, 4) + "x"; }
};
