#pragma once
// Hitbox - enlarges the hitbox of nearby entities, Horion's combat module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

#include <unordered_map>
#include <utility>

class Hitbox : public ModuleBase<Hitbox>
{
public:
    NumberSetting mHeight = NumberSetting("Height", "Hitbox height", 1.8f, 0.6f, 10.f, 0.1f);
    NumberSetting mWidth = NumberSetting("Width", "Hitbox width", 0.6f, 0.2f, 10.f, 0.1f);
    NumberSetting mRange = NumberSetting("Range", "Only enlarge entities inside this distance", 16.f, 2.f, 64.f, 1.f);

    Hitbox() : ModuleBase<Hitbox>("Hitbox", "Increase an entity's hitbox size", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mHeight, &mWidth, &mRange);
        mNames = {{Lowercase, "hitbox"}, {LowercaseSpaced, "hit box"}, {Normal, "Hitbox"}, {NormalSpaced, "Hit Box"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

private:
    // Restores the original sizes when the module or the entity goes away.
    std::unordered_map<class Actor*, std::pair<float, float>> mOriginal;
};
