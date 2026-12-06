#pragma once
// ViewModel - moves your hand model around.

#include <Features/Modules/Module.hpp>
#include <cstdio>

#include <Features/Modules/Setting.hpp>

class ViewModel : public ModuleBase<ViewModel>
{
public:
    // Horion's ViewModel registers: Reset, Translate, Scale, then the three
    // translate and three scale axes.
    BoolSetting mReset = BoolSetting("Reset", "Hide the hand model completely", false);
    BoolSetting mTranslate = BoolSetting("Translate", "Apply the translations", true);
    BoolSetting mScaleOn = BoolSetting("Scale", "Apply the scale", true);
    NumberSetting mTranslateX = NumberSetting("TranslateX", "Horizontal offset", 0.f, -2.f, 2.f, 0.05f);
    NumberSetting mTranslateY = NumberSetting("TranslateY", "Vertical offset", 0.f, -2.f, 2.f, 0.05f);
    NumberSetting mTranslateZ = NumberSetting("TranslateZ", "Depth offset", 0.f, -2.f, 2.f, 0.05f);
    NumberSetting mScaleX = NumberSetting("ScaleX", "Horizontal scale", 1.f, 0.f, 2.f, 0.05f);
    NumberSetting mScaleY = NumberSetting("ScaleY", "Vertical scale", 1.f, 0.f, 2.f, 0.05f);
    NumberSetting mScaleZ = NumberSetting("ScaleZ", "Depth scale", 1.f, 0.f, 2.f, 0.05f);

    ViewModel() : ModuleBase<ViewModel>("ViewModel", "Custom item view model", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mReset, &mTranslate, &mScaleOn, &mTranslateX, &mTranslateY, &mTranslateZ, &mScaleX, &mScaleY,
                    &mScaleZ);
        mNames = {{Lowercase, "viewmodel"},
                  {LowercaseSpaced, "view model"},
                  {Normal, "ViewModel"},
                  {NormalSpaced, "View Model"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onItemRenderer(class ItemRendererEvent& event);

    std::string getSettingDisplay() override
    {
        char buffer[24];
        snprintf(buffer, sizeof(buffer), "%.2fx", mScaleOn.mValue ? mScaleX.mValue : 1.f);
        return buffer;
    }
};
