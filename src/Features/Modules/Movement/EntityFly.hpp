#pragma once
// EntityFly - flies whatever you are riding.
//
// When you sit in a boat, a minecart or on a horse, this drives the vehicle
// itself instead of your player: the vehicle is the entity the game moves with
// your input, so writing its state gives you full control over it (forward,
// strafe, up and down) and the server follows because the vehicle position is
// what the client reports.

#include <Features/Modules/Module.hpp>
#include <Features/Modules/Setting.hpp>

class EntityFly : public ModuleBase<EntityFly>
{
public:
    enum class Mode
    {
        Velocity,
        Position,
    };

    EnumSettingT<Mode> mMode = EnumSettingT<Mode>("Mode", "How the vehicle is moved", Mode::Velocity, "Velocity",
                                                  "Position");
    NumberSetting mSpeed = NumberSetting("Speed", "Horizontal speed", 1.2f, 0.1f, 6.f, 0.1f);
    NumberSetting mVertical = NumberSetting("Vertical Speed", "Up and down speed", 1.f, 0.1f, 6.f, 0.1f);
    BoolSetting mGlide = BoolSetting("Glide", "Keep the vehicle hovering when no key is pressed", true);
    BoolSetting mAntiDismount = BoolSetting("Anti Dismount", "Block the dismount packet while flying", true);

    EntityFly() : ModuleBase<EntityFly>("EntityFly", "Flies the boat, minecart or horse you are sitting in",
                                       ModuleCategory::Movement, 0, false)
    {
        addSettings(&mMode, &mSpeed, &mVertical, &mGlide, &mAntiDismount);
        mNames = {{Lowercase, "entityfly"},
                  {LowercaseSpaced, "entity fly"},
                  {Normal, "EntityFly"},
                  {NormalSpaced, "Entity Fly"}};
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTick(class BaseTickEvent& event);

    std::string getSettingDisplay() override { return std::to_string(mSpeed.mValue).substr(0, 4); }

private:
    // The body of onBaseTick, guarded against bad component pointers.
    void tick(class BaseTickEvent& event);

    // The vehicle the player is sitting in, or nullptr.
    static class Actor* ridingActor(class Actor* player);

    glm::vec3 mPos = glm::vec3(0.f);
    bool mHasPos = false;
};
