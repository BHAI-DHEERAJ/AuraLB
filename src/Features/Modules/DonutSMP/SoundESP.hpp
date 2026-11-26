#pragma once
//
// AuraLB - DonutSMP
//
// SoundESP
//
// Shows where in-game sounds happened, with a directional indicator so you
// can tell roughly which way the sound came from.
//
// How it works
// ------------
// The client receives a `PlaySoundPacket` for every sound the server plays
// that the client is close enough to hear. That packet carries the sound
// name and the position it happened at, which is exactly the data needed for
// a sound ESP.
//
// The packet only arrives for sounds that are within earshot of the player,
// so the ESP cannot see the whole world - that is a limitation of the
// protocol, not of this module. Everything the packet provides is used here:
// position (approximate location), sound name (type) and the category it
// falls into.
//
// Categories
// ----------
//   * Block interactions - door / trapdoor / button / lever / chest open
//   * Containers        - chest, barrel, shulker, furnace open
//   * Pistons/Mechanisms- piston, dispenser, dropper, observer, portal
//   * Animals           - mob sounds (cow, pig, chicken, wolf, ...)
//   * Environment       - rain, thunder, cave, water, lava, ambient
//

#include <Features/Modules/Module.hpp>

#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class SoundESP : public ModuleBase<SoundESP>
{
public:
    enum class SoundCategory {
        BlockInteraction,
        Container,
        Mechanism,
        Animal,
        Environment
    };

    struct SoundEntry
    {
        glm::vec3 pos = glm::vec3(0, 0, 0);
        std::string name;        // the raw sound name from the packet
        std::string displayName; // a readable version of it
        SoundCategory category = SoundCategory::Environment;
        float volume = 1.f;
        float pitch = 1.f;
        std::chrono::steady_clock::time_point time = {};
    };

    SoundESP() : ModuleBase("SoundESP", "Shows the location and direction of in-game sounds",
                             ModuleCategory::DonutSMP, 0, false) {
        addSettings(
            &mShowBlockInteractions,
            &mShowContainers,
            &mShowMechanisms,
            &mShowAnimals,
            &mShowEnvironment,
            &mMaxDistance,
            &mSoundLifetime,
            &mMaxSounds,
            &mRenderMarker,
            &mRenderDirection,
            &mRenderText,
            &mRenderTracer,
            &mMarkerSize,
            &mShowCategoryIcon,
            &mOpacity
        );

        mNames = {
            {Lowercase, "soundsesp"},
            {LowercaseSpaced, "sound esp"},
            {Normal, "SoundESP"},
            {NormalSpaced, "Sound ESP"}
        };
    }

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onRenderEvent(class RenderEvent& event);
    void onPacketInEvent(class PacketInEvent& event);

    std::string getSettingDisplay() override {
        return "Sounds";
    }

private:
    // ---------------- Category filters ----------------
    BoolSetting mShowBlockInteractions = BoolSetting("Block Interactions", "Shows sounds from doors, buttons, levers and other blocks", true);
    BoolSetting mShowContainers = BoolSetting("Containers", "Shows sounds from chests, barrels, shulkers and furnaces", true);
    BoolSetting mShowMechanisms = BoolSetting("Pistons / Mechanisms", "Shows sounds from pistons, dispensers, droppers and portals", true);
    BoolSetting mShowAnimals = BoolSetting("Animals", "Shows sounds made by animals and mobs", true);
    BoolSetting mShowEnvironment = BoolSetting("Environment", "Shows ambient sounds such as rain, thunder and cave ambience", true);

    // ---------------- Visibility ----------------
    NumberSetting mMaxDistance = NumberSetting("Max Distance", "Maximum distance at which a sound is shown", 48.f, 4.f, 128.f, 1.f);
    NumberSetting mSoundLifetime = NumberSetting("Sound Lifetime", "How long a sound marker stays visible (ms)", 3000.f, 250.f, 30000.f, 100.f);
    NumberSetting mMaxSounds = NumberSetting("Max Sounds", "Maximum number of sound markers kept at once", 64.f, 4.f, 256.f, 1.f);

    // ---------------- Rendering ----------------
    BoolSetting mRenderMarker = BoolSetting("Render Marker", "Draws a marker at the position of the sound", true);
    BoolSetting mRenderDirection = BoolSetting("Render Direction", "Draws a directional indicator showing where the sound came from", true);
    BoolSetting mRenderText = BoolSetting("Render Text", "Shows the name of the sound next to the marker", true);
    BoolSetting mRenderTracer = BoolSetting("Render Tracer", "Draws a line from the player to the sound", true);
    NumberSetting mMarkerSize = NumberSetting("Marker Size", "Size of the sound marker", 4.f, 1.f, 20.f, 0.5f);
    BoolSetting mShowCategoryIcon = BoolSetting("Category Icon", "Uses a different colour per sound category", true);
    NumberSetting mOpacity = NumberSetting("Opacity", "Opacity of the sound markers", 0.9f, 0.f, 1.f, 0.01f);

    // ---------------- Runtime ----------------
    std::vector<SoundEntry> mSounds;
    std::mutex mSoundMutex;

    static SoundCategory categorize(const std::string& lowerName);
    static std::string prettify(const std::string& lowerName);

    bool isCategoryEnabled(SoundCategory category) const;
    ImColor colorForCategory(SoundCategory category) const;
    const char* categoryIcon(SoundCategory category) const;
    const char* categoryName(SoundCategory category) const;
};
