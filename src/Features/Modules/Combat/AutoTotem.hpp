#pragma once
//
// AuraLB - AutoTotem module
//
// Automatically keeps a totem of undying in the offhand slot.
//
// A totem of undying is the item that saves you from dying. When it is in
// the offhand slot and you would die, it is used instead and you survive.
//
// The module looks through the inventory for a totem. When it finds one and
// the offhand slot is empty, the totem is moved into the offhand with a
// MobEquipment packet, which is the same way the game itself equips the
// offhand.
//
// When the totem is used up it is consumed and the offhand slot is empty
// again, so the module puts the next totem into the offhand.
//
// The module can be told to only do this when the player is actually in
// danger, so that the totem is not wasted when it is not needed.
//

#include <Features/Modules/Module.hpp>

#include <string>

class AutoTotem : public ModuleBase<AutoTotem>
{
public:
    // The mode of the module.
    enum class Mode
    {
        // The totem is put into the offhand as soon as one is found.
        Always,
        // The totem is only put into the offhand when the health of the
        // player is below the given amount of hearts.
        LowHealth,
        // The totem is only put into the offhand when the player is about to
        // take damage.
        OnDamage,
        // The totem is only put into the offhand right before the player
        // attacks something.
        OnAttack,
    };

    EnumSettingT<Mode> mMode = EnumSettingT<Mode>("Mode", "When the totem should be equipped", Mode::Always, "Always", "Low Health", "On Damage", "On Attack");

    // The amount of hearts below which the totem is equipped. Only used in
    // the "Low Health" mode.
    NumberSetting mHealth = NumberSetting("Health", "The amount of hearts below which the totem is equipped", 10, 1, 20, 1);

    // The delay between two totem placements, in milliseconds. Placing a
    // totem too fast makes the server drop the packet.
    NumberSetting mDelay = NumberSetting("Delay", "The delay between two placements, in milliseconds", 100, 0, 2000, 10);

    // Also put the totem into the main hand. This is useful when the totem
    // should be used right away.
    BoolSetting mAlsoMainHand = BoolSetting("Also Main Hand", "Also put the totem into the main hand", false);

    // Show a message when a totem was equipped.
    BoolSetting mShowNotification = BoolSetting("Show Notification", "Show a message when a totem was equipped", true);

    AutoTotem() : ModuleBase("AutoTotem", "Automatically puts a totem in your offhand", ModuleCategory::Combat, 0, false)
    {
        addSettings(&mMode, &mHealth, &mDelay, &mAlsoMainHand, &mShowNotification);

        VISIBILITY_CONDITION(mHealth, mMode.mValue == Mode::LowHealth);

        mNames = {
            {Lowercase, "autototem"},
            {LowercaseSpaced, "auto totem"},
            {Normal, "AutoTotem"},
            {NormalSpaced, "Auto Totem"},
        };
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onPacketOutEvent(class PacketOutEvent& event);

private:
    // Returns the slot of a totem in the inventory, -1 when there is none.
    int findTotem();

    // Returns true when the item in the slot is a totem of undying.
    static bool isTotem(class ItemStack* stack);

    // Puts the totem of the given slot into the offhand.
    bool equipTotem(int slot);

    // The health of the player the last time it was checked.
    float mLastHealth = 0.f;
    // The amount of health that was lost since the last tick.
    float mDamageTaken = 0.f;
    // The time of the last placement.
    uint64_t mLastPlace = 0;
    // Set when the player attacks something, so the totem is equipped
    // before the next tick.
    bool mAttacking = false;
};
