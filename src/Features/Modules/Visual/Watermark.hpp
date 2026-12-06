#pragma once
// Watermark - draws the client name in the corner of the screen.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class Watermark : public ModuleBase<Watermark>
{
public:
    enum class Corner
    {
        TopLeft,
        TopRight,
        BottomLeft,
        BottomRight
    };

    EnumSettingT<Corner> mCorner = EnumSettingT<Corner>("Corner", "Where the watermark is drawn", Corner::TopLeft,
                                                       "Top Left", "Top Right", "Bottom Left", "Bottom Right");
    BoolSetting mFps = BoolSetting("FPS", "Show the frame rate", true);
    BoolSetting mPing = BoolSetting("Ping", "Show the ping", false);
    BoolSetting mArraylist = BoolSetting("ArrayList", "Show the enabled module list", true);

    Watermark() : ModuleBase<Watermark>("Watermark", "Draws the client name on screen", ModuleCategory::Visual, 0, false)
    {
        addSettings(&mCorner, &mFps, &mPing, &mArraylist);
        mNames = {{Lowercase, "watermark"},
                  {LowercaseSpaced, "watermark"},
                  {Normal, "Watermark"},
                  {NormalSpaced, "Watermark"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onRender(class RenderEvent& event);

    std::string getSettingDisplay() override { return mCorner.mValues[mCorner.as<int>()]; }
};
