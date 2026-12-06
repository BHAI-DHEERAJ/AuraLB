#pragma once
// AntiImmobile - clears the immobile flag some servers set to freeze you.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class AntiImmobile : public ModuleBase<AntiImmobile>
{
public:
    AntiImmobile()
        : ModuleBase<AntiImmobile>("AntiImmobile", "Disables immobile flag set by some servers to prevent you from moving",
                                   ModuleCategory::Misc, 0, false)
    {
        mNames = {{Lowercase, "antiimmobile"},
                  {LowercaseSpaced, "anti immobile"},
                  {Normal, "AntiImmobile"},
                  {NormalSpaced, "Anti Immobile"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
};
