#pragma once
// CrystalAura - places and pops end crystals around players, Horion's module.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class CrystalAura : public ModuleBase<CrystalAura>
{
public:
    NumberSetting mRange = NumberSetting("Range", "Crystal destroy range", 5.f, 1.f, 10.f, 1.f);
    NumberSetting mCrystalRange = NumberSetting("Crystal Range", "Enhanced destroy range", 10.f, 1.f, 15.f, 1.f);
    NumberSetting mPlaceRange = NumberSetting("Place Range", "Range to search for obsidian to place on", 3.f, 1.f, 5.f, 1.f);
    NumberSetting mPlayerRange = NumberSetting("Player Range", "Only act on players this close", 6.f, 1.f, 10.f, 1.f);

    BoolSetting mAutoSelect = BoolSetting("Auto Select", "Switch to the crystal slot automatically", true);
    BoolSetting mAutoPlace = BoolSetting("Autoplace", "Place crystals on obsidian", true);
    BoolSetting mEnhancedPlace = BoolSetting("Enhance Place", "Search around the target instead of the crosshair", false);
    BoolSetting mEnhancedDestroy = BoolSetting("Enhance Destroy", "Pop crystals near the target too", false);
    BoolSetting mPreview = BoolSetting("Preview", "Draw the block a crystal would go on", false);

    CrystalAura() : ModuleBase<CrystalAura>("CrystalAura", "Destroys nearby Crystals", ModuleCategory::Combat, VK_NUMPAD0, false)
    {
        addSettings(&mRange, &mCrystalRange, &mPlaceRange, &mPlayerRange, &mAutoSelect, &mAutoPlace,
                    &mEnhancedPlace, &mEnhancedDestroy, &mPreview);
        mNames = {{Lowercase, "crystalaura"},
                  {LowercaseSpaced, "crystal aura"},
                  {Normal, "CrystalAura"},
                  {NormalSpaced, "Crystal Aura"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);
    void onRender(class RenderEvent& event);

private:
    int mDelay = 0;
    int mPreviousSlot = -1;
    bool mRestoreSlot = false;
    glm::ivec3 mPreviewPos{};
    bool mHasPreview = false;

    int findCrystalSlot(class Actor* player);
    bool placeOn(class Actor* player, const glm::ivec3& blockPos);
    void destroyCrystals(class Actor* player);
};
