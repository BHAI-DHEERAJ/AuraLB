#pragma once
//
// AuraLB - ChestAura
//
// Opens nearby chests automatically.
//
// Anticheat safety
// ----------------
// The server knows which blocks it sent to the client and how far the
// player can reach. If the client opens a chest that it could not see, or
// that is out of reach, the server sees an interaction it never expected and
// the anticheat flags it.
//
// This module therefore only opens a chest when all of the following hold:
//
//   * The chest is within the reach of the player (the same reach the server
//     uses, a bit under 5 blocks).
//   * There is line of sight from the player's eyes to the chest, so the
//     chest is not behind a wall.
//
// A chest that does not pass those checks is skipped. That means a chest
// that is loaded in the client but hidden behind a wall is never opened,
// which is exactly what the anticheat is looking for.
//

#include <Features/Modules/Module.hpp>

class ChestAura : public ModuleBase<ChestAura>
{
public:
    NumberSetting mRange = NumberSetting("Range", "How far around the player chests are looked for", 4, 0, 15, 1);
    NumberSetting mDelay = NumberSetting("Delay", "Time between opening chests (ms)", 100, 0, 150, 1);
    BoolSetting mRequireLineOfSight = BoolSetting("Require Line Of Sight", "Only opens a chest when it can actually be seen. Turning this off makes the anticheat able to flag the client", true);
    BoolSetting mRequireReach = BoolSetting("Require Reach", "Only opens a chest that is within the reach of the player", true);
    BoolSetting mOnlyLoaded = BoolSetting("Only Loaded Chunks", "Only looks at chests in chunks the server has sent", true);

    ChestAura() : ModuleBase("ChestAura", "Opens nearby chests automatically", ModuleCategory::Player, 0, false)
    {
        addSettings(
            &mRange,
            &mDelay,
            &mRequireLineOfSight,
            &mRequireReach,
            &mOnlyLoaded
        );

        mNames = {
            {Lowercase, "chestaura"},
            {LowercaseSpaced, "chest aura"},
            {Normal, "ChestAura"},
            {NormalSpaced, "Chest Aura"}
        };
    };

    bool mIsChestOpened = false;
    uint64_t mTimeOfLastChestOpen = 0;
    std::vector<glm::ivec3> mOpenedChestPositions;

    void onEnable() override;
    void onDisable() override;
    void onBaseTickEvent(class BaseTickEvent& event);
    void onPacketInEvent(class PacketInEvent& event);

private:
    // True when the player can see the block at the given position.
    bool hasLineOfSight(const glm::vec3& playerPos, const glm::vec3& targetPos) const;

    // True when the chunk of the position has been sent by the server.
    bool isChunkLoaded(const glm::ivec3& pos) const;
};
