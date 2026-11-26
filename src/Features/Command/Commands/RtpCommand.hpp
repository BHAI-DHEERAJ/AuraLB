#pragma once
//
// AuraLB - rtp command
//
// Searches the chunks the client has loaded for a base-like structure and
// teleports the player to it.
//
// Usage:
//   .rtp                 - search the dimension you are in
//   .rtp end             - search the end
//   .rtp nether          - search the nether
//   .rtp end nether      - search both, the order does not matter
//
// What "base" means here
// ---------------------
// A chunk is scored by the amount of *storage and machine* blocks it holds.
// Every block type that a player uses to store things or to move items around
// counts towards the score:
//
//   chests, trapped chests, ender chests, barrels, shulker boxes,
//   bookshelves, hoppers, dispensers, droppers, furnaces, blast furnaces,
//   smokers, brewing stands, enchanting tables, anvils, jukeboxes, lecterns,
//   decorated pots, campfires, beehives, crafters, pistons, observers and
//   the redstone parts.
//
// A chunk with 4 or more chests already counts as a base, which is the
// classic "someone stores their stuff here" signal.
//
// Bedrock API limits - please read
// --------------------------------
// The client only ever receives the chunk data of the chunks that are near
// the player. The server never sends the rest of the world, so this command
// can only search the chunks that are currently loaded. It cannot find a
// base that is outside of the loaded area, and it does not read any
// container contents - only the block types and their positions, which is all
// the client has access to.
//

#include <Features/Command/Command.hpp>

#include <string>
#include <vector>

class RtpCommand : public Command
{
public:
    RtpCommand() : Command("rtp") {}

    void execute(const std::vector<std::string>& args) override;
    [[nodiscard]] std::vector<std::string> getAliases() const override;
    [[nodiscard]] std::string getDescription() const override;
    [[nodiscard]] std::string getUsage() const override;

private:
    // The dimension the search should run in.
    enum class Dimension
    {
        Overworld,
        Nether,
        TheEnd
    };

    // The dimension the player is currently standing in. This is worked out
    // from the build height of the world, because the client only ever has
    // one dimension loaded at a time.
    enum class CurrentDimension
    {
        Overworld,
        Nether,
        TheEnd,
        Unknown
    };

    // Parses the dimension argument.
    static bool parseDimension(const std::string& arg, Dimension& out);

    // The readable name of a dimension.
    static const char* dimensionName(Dimension dimension);

    // The readable name of the dimension the player is in.
    static const char* currentDimensionName(CurrentDimension dimension);

    // Works out the dimension the player is in from the build height.
    static CurrentDimension detectDimensionSafe();

    // Picks the dimension to search out of the requested ones, preferring the
    // dimension the player is currently in.
    static Dimension pickTargetDimension(CurrentDimension current, bool wantsOverworld, bool wantsNether, bool wantsEnd);

    // Resolves the dimension to search. When no dimension was named the
    // current dimension of the player is used.
    static Dimension resolveDimension(CurrentDimension current, bool wantsOverworld, bool wantsNether, bool wantsEnd);

    // Searches the loaded chunks and teleports to the best match.
    void searchAndTeleport(Dimension dimension);

    // Kicks the player off the server (used by the instant kick option).
    static void kickPlayer();
};
