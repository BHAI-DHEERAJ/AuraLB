//
// AuraLB - DonutSMP
//
// BaseFinder implementation.
//

#include "BaseFinder.hpp"
#include "DonutSMPUtils.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <tuple>
#include <unordered_map>

#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/BlockChangedEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Chunk/LevelChunk.hpp>
#include <SDK/Minecraft/World/Chunk/SubChunk.hpp>
#include <SDK/Minecraft/World/Chunk/SubChunkBlockStorage.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    // Maximum amount a single signal may contribute to the score. The values
    // are deliberately balanced so that no single signal can reach the
    // "very high" tier on its own - two or more agreeing signals are needed.
    constexpr float MaxSignalScore = 34.f;

    // Signal weights (relative to MaxSignalScore).
    constexpr float StorageWeight = 1.0f;
    constexpr float ActivityWeight = 0.75f;
    constexpr float ManmadeWeight = 0.7f;
    constexpr float DefensiveWeight = 0.85f;
    constexpr float OreWeight = 0.6f;
    constexpr float PatternWeight = 0.8f;

    // The geode signal is intentionally *weak* (see GeodeMaxContribution
    // below). A geode on its own is natural generation and must never mark a
    // chunk as a base. It only becomes relevant in combination with other
    // signals, or when it is a big / high level geode, which hints at a
    // player having lived near it for a while.

    // Counts at which a signal is considered "fully fired".
    constexpr int StorageFull = 6;
    constexpr int ActivityFull = 4;
    constexpr int ManmadeFull = 60;
    constexpr int DefensiveFull = 25;
    constexpr int OreFull = 20;
    constexpr int PatternFull = 3;

    // A small, low level geode scores nothing at all.
    constexpr int GeodeSmallBlocks = 6;
    constexpr float GeodeMaxContribution = 18.f;

    std::string baseFinderToLower(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

}

void BaseFinder::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &BaseFinder::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &BaseFinder::onRenderEvent>(this);
    gFeatureManager->mDispatcher->listen<BlockChangedEvent, &BaseFinder::onBlockChangedEvent>(this);

    {
        std::lock_guard<std::mutex> lock(mChunkMutex);
        mChunks.clear();
        mScanQueue.clear();
        mActiveScans.clear();
        mDirtyChunks.clear();
    }
    mHovering = false;
}

void BaseFinder::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &BaseFinder::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &BaseFinder::onRenderEvent>(this);
    gFeatureManager->mDispatcher->deafen<BlockChangedEvent, &BaseFinder::onBlockChangedEvent>(this);

    std::lock_guard<std::mutex> lock(mChunkMutex);
    mChunks.clear();
    mScanQueue.clear();
    mActiveScans.clear();
    mDirtyChunks.clear();
    mHovering = false;
}

void BaseFinder::onBaseTickEvent(BaseTickEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const int radius = static_cast<int>(mScanRadius.as<int>());
    const glm::vec3 playerPos = *player->getPos();
    const int pcx = static_cast<int>(std::floor(playerPos.x)) >> 4;
    const int pcz = static_cast<int>(std::floor(playerPos.z)) >> 4;

    // Rebuild the scan queue for the current radius. Chunks that are already
    // scanned and still fresh are skipped.
    const auto now = std::chrono::steady_clock::now();
    const auto interval = std::chrono::milliseconds(static_cast<int>(mScanInterval.as<int>()));

    std::vector<std::pair<int, int>> queue;
    for (int dx = -radius; dx <= radius; dx++)
    {
        for (int dz = -radius; dz <= radius; dz++)
        {
            // Skip the corners of the square radius to keep the scan area round.
            if (dx * dx + dz * dz > radius * radius) continue;

            std::pair<int, int> pos = { pcx + dx, pcz + dz };
            bool needsScan = true;
            {
                std::lock_guard<std::mutex> lock(mChunkMutex);
                auto it = mChunks.find(pos);
                if (it != mChunks.end())
                {
                    if (now - it->second.lastScan < interval) needsScan = false;
                }
            }
            if (needsScan) queue.push_back(pos);
        }
    }

    // Chunks in which a block was placed or broken are re-scanned straight
    // away, so the highlights follow a base while it is being built.
    {
        std::lock_guard<std::mutex> lock(mChunkMutex);
        for (const auto& pos : mDirtyChunks)
        {
            const int dx = pos.first - pcx;
            const int dz = pos.second - pcz;
            if (dx * dx + dz * dz > radius * radius) continue;
            // Only add it if it is not already queued.
            if (std::find(queue.begin(), queue.end(), pos) == queue.end())
            {
                queue.push_back(pos);
            }
        }
        mDirtyChunks.clear();
    }

    // Prefer to scan chunks closer to the player first so that the overlay
    // fills in around the player rather than at the edge of the radius.
    std::stable_sort(queue.begin(), queue.end(), [&](const std::pair<int, int>& a, const std::pair<int, int>& b) {
        int da = (a.first - pcx) * (a.first - pcx) + (a.second - pcz) * (a.second - pcz);
        int db = (b.first - pcx) * (b.first - pcx) + (b.second - pcz) * (b.second - pcz);
        return da < db;
    });

    {
        std::lock_guard<std::mutex> lock(mChunkMutex);
        mScanQueue = std::move(queue);
    }

    // Scan at most `mMaxChunksPerTick` chunks per tick to keep the frame time
    // low. Scanning a chunk means reading every block of it, so this needs to
    // be budgeted.
    const int budget = static_cast<int>(mMaxChunksPerTick.as<int>());
    int scanned = 0;
    while (scanned < budget)
    {
        std::pair<int, int> target = { 0, 0 };
        bool haveTarget = false;
        {
            std::lock_guard<std::mutex> lock(mChunkMutex);
            if (!mScanQueue.empty())
            {
                target = mScanQueue.front();
                mScanQueue.erase(mScanQueue.begin());
                haveTarget = true;
            }
        }
        if (!haveTarget) break;

        ChunkData data;
        if (!scanChunk(target.first, target.second, data)) continue;
        data.lastScan = std::chrono::steady_clock::now();
        data.score = computeScore(data);

        std::lock_guard<std::mutex> lock(mChunkMutex);
        mChunks[target] = std::move(data);
        scanned++;
    }
}

bool BaseFinder::scanChunk(int chunkX, int chunkZ, ChunkData& outData)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return false;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return false;

    ChunkPos chunkPos(chunkX, chunkZ);
    LevelChunk* chunk = blockSource->getChunk(chunkPos);
    if (!chunk) return false;

    outData.chunkX = chunkX;
    outData.chunkZ = chunkZ;

    const auto& subChunks = chunk->getSubChunks();
    if (subChunks.empty()) return false;

    const int minY = blockSource->getBuildDepth();
    const int maxY = blockSource->getBuildHeight();

    // We store the block name of every position of the chunk, grouped by
    // horizontal layer, so we can look at the horizontal neighbours
    // afterwards to find structural patterns.
    std::map<int, std::unordered_map<int, std::string>> slices;

    for (const auto& subChunk : subChunks)
    {
        SubChunkBlockStorage* storage = subChunk.mBlocksReadPtr[0];
        if (!storage) continue;

        const int subY = subChunk.mAbsoluteIndex * 16;

        for (uint16_t x = 0; x < 16; x++)
        {
            for (uint16_t z = 0; z < 16; z++)
            {
                for (uint16_t y = 0; y < 16; y++)
                {
                    const uint16_t elementId = (x * 0x10 + z) * 0x10 + (y & 0xf);
                    const Block* block = storage->getElement(elementId);
                    if (!block || !block->mLegacy) continue;
                    if (block->mLegacy->getBlockId() == 0) continue;

                    const int worldY = subY + static_cast<int>(y);
                    if (worldY < minY || worldY >= maxY) continue;

                    std::string name = baseFinderToLower(block->mLegacy->mName);
                    if (name.empty()) continue;

                    // ---- Signal: containers / storage ----
                    if (DonutSMP::isContainerBlockName(name))
                    {
                        outData.containerCount++;
                        outData.interestingBlocks[name]++;
                    }

                    // ---- Signal: activity blocks ----
                    if (DonutSMP::isActivityBlockName(name))
                    {
                        outData.activityCount++;
                        outData.interestingBlocks[name]++;
                    }

                    // ---- Signal: built blocks ----
                    if (DonutSMP::isManmadeBlockName(name))
                    {
                        outData.manmadeCount++;
                    }

                    // ---- Signal: defensive blocks ----
                    if (DonutSMP::isDefensiveBlockName(name))
                    {
                        outData.defensiveCount++;
                    }

                    // ---- Signal: ores ----
                    if (DonutSMP::isOreBlockName(name))
                    {
                        outData.oreCount++;
                        outData.interestingBlocks[name]++;
                    }

                    // ---- Signal: amethyst geodes ----
                    if (DonutSMP::isAmethystBlockName(name))
                    {
                        outData.amethystCount++;
                        outData.interestingBlocks[name]++;

                        // Budding amethyst is the part that grows over time,
                        // so it is the strongest hint that a player has been
                        // near the geode for a while.
                        if (name.find("budding") != std::string::npos)
                        {
                            outData.buddingAmethystCount++;
                            outData.geodeLevel = std::max(outData.geodeLevel, 3);
                        }
                        else if (name.find("tinted") != std::string::npos)
                        {
                            // The tinted outer shell marks a geode that is
                            // still "fresh" - it has not been grown into yet.
                            outData.geodeLevel = std::max(outData.geodeLevel, 1);
                        }
                        else if (name.find("cluster") != std::string::npos)
                        {
                            // Small amethyst clusters grow inside a geode and
                            // are a mid level signal.
                            outData.geodeLevel = std::max(outData.geodeLevel, 2);
                        }
                        else
                        {
                            // Plain amethyst blocks, e.g. a player built with
                            // them. This is a deliberate build, so it counts a
                            // little more than natural generation.
                            outData.geodeLevel = std::max(outData.geodeLevel, 2);
                        }
                    }

                    // ---- Layer bookkeeping for the pattern detection ----
                    slices[worldY][(x << 8) | z] = name;
                }
            }
        }
    }

    // ---- Signal: structural patterns ----
    // A pattern is a horizontal run of at least 4 identical blocks in a
    // single layer. A natural cave or a generated hill does not produce long
    // runs of the same block type, but a player built wall or floor does.
    for (auto& [y, slice] : slices)
    {
        // Horizontal runs along X.
        for (int z = 0; z < 16; z++)
        {
            int run = 0;
            std::string current;
            for (int x = 0; x < 16; x++)
            {
                auto it = slice.find((x << 8) | z);
                if (it == slice.end()) { run = 0; current.clear(); continue; }
                if (it->second == current && !current.empty())
                {
                    run++;
                }
                else
                {
                    current = it->second;
                    run = 1;
                }
                if (run >= 4)
                {
                    outData.patternCount++;
                    outData.interestingBlocks[current]++;
                    // Only count one pattern per run, not per block.
                    run = 3;
                }
            }
        }

        // Horizontal runs along Z.
        for (int x = 0; x < 16; x++)
        {
            int run = 0;
            std::string current;
            for (int z = 0; z < 16; z++)
            {
                auto it = slice.find((x << 8) | z);
                if (it == slice.end()) { run = 0; current.clear(); continue; }
                if (it->second == current && !current.empty())
                {
                    run++;
                }
                else
                {
                    current = it->second;
                    run = 1;
                }
                if (run >= 4)
                {
                    outData.patternCount++;
                    outData.interestingBlocks[current]++;
                    run = 3;
                }
            }
        }
    }

    return true;
}

float BaseFinder::computeScore(ChunkData& data)
{
    data.firedSignals.clear();

    float score = 0.f;

    auto addSignal = [&](Signal signal, float contribution) {
        if (contribution <= 0.f) return;
        score += contribution;
        data.firedSignals.push_back(signal);
    };

    if (mEnabledFilters)
    {
        if (mDetectStorage && data.containerCount > 0)
        {
            const float t = std::min(1.f, data.containerCount / static_cast<float>(StorageFull));
            addSignal(Signal::Storage, t * MaxSignalScore * StorageWeight);
        }
        if (mDetectActivity && data.activityCount > 0)
        {
            const float t = std::min(1.f, data.activityCount / static_cast<float>(ActivityFull));
            addSignal(Signal::Activity, t * MaxSignalScore * ActivityWeight);
        }
        if (mDetectManmade && data.manmadeCount > 0)
        {
            const float t = std::min(1.f, data.manmadeCount / static_cast<float>(ManmadeFull));
            addSignal(Signal::Manmade, t * MaxSignalScore * ManmadeWeight);
        }
        if (mDetectDefensive && data.defensiveCount > 0)
        {
            const float t = std::min(1.f, data.defensiveCount / static_cast<float>(DefensiveFull));
            addSignal(Signal::Defensive, t * MaxSignalScore * DefensiveWeight);
        }
        if (mDetectOres && data.oreCount > 0)
        {
            const float t = std::min(1.f, data.oreCount / static_cast<float>(OreFull));
            addSignal(Signal::Ore, t * MaxSignalScore * OreWeight);
        }
        if (mDetectPatterns && data.patternCount > 0)
        {
            const float t = std::min(1.f, data.patternCount / static_cast<float>(PatternFull));
            addSignal(Signal::Pattern, t * MaxSignalScore * PatternWeight);
        }

        // The geode is a weak signal on its own. A small geode with only low
        // level amethyst scores nothing at all - that is normal world
        // generation. Bigger / higher level geodes contribute a bit more,
        // which may hint at a player having lived near it for a while, but it
        // can never be the sole reason a chunk is flagged.
        if (mDetectGeodes && data.amethystCount > 0)
        {
            float geodeContribution = 0.f;

            // NOTE: "small" is a macro in the Windows SDK (rpcndr.h), so
            // the variable must not be called that.
            const bool isSmallGeode = data.amethystCount < GeodeSmallBlocks;
            if (!isSmallGeode)
            {
                const float sizeFactor = std::min(1.f, (data.amethystCount - GeodeSmallBlocks) / 18.f);
                // The level factor grades how "involved" the geode is:
                //   level 1 = tinted shell only (fresh, natural)   -> 0.35
                //   level 2 = plain amethyst / clusters            -> 0.65
                //   level 3 = budding amethyst (has been growing)  -> 1.00
                // Budding amethyst means the geode has been growing for a
                // while, which is the strongest (but still weak) hint.
                const float levelFactor =
                    data.geodeLevel >= 3 ? 1.f
                    : (data.geodeLevel >= 2 ? 0.65f : 0.35f);

                geodeContribution = sizeFactor * levelFactor * GeodeMaxContribution;
            }

            if (geodeContribution > 0.f)
            {
                addSignal(Signal::Geode, geodeContribution);
            }
        }
    }

    return std::min(100.f, score);
}

BaseFinder::Confidence BaseFinder::confidenceFor(float score) const
{
    if (score >= 70.f) return Confidence::VeryHigh;
    if (score >= 48.f) return Confidence::High;
    if (score >= 28.f) return Confidence::Moderate;
    return Confidence::Low;
}

ImColor BaseFinder::colorFor(Confidence confidence) const
{
    switch (confidence)
    {
    case Confidence::VeryHigh: return mConfidenceVeryHigh.getAsImColor();
    case Confidence::High: return mConfidenceHigh.getAsImColor();
    case Confidence::Moderate: return mConfidenceModerate.getAsImColor();
    case Confidence::Low:
    default: return mConfidenceLow.getAsImColor();
    }
}

std::string BaseFinder::confidenceName(Confidence confidence) const
{
    switch (confidence)
    {
    case Confidence::VeryHigh: return "Very High";
    case Confidence::High: return "High";
    case Confidence::Moderate: return "Moderate";
    case Confidence::Low:
    default: return "Low";
    }
}

std::string BaseFinder::buildReason(const ChunkData& data) const
{
    std::string reason;

    auto append = [&](const std::string& text) {
        if (!reason.empty()) reason += ", ";
        reason += text;
    };

    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Storage) != data.firedSignals.end())
        append(std::to_string(data.containerCount) + " container(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Activity) != data.firedSignals.end())
        append(std::to_string(data.activityCount) + " activity block(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Defensive) != data.firedSignals.end())
        append(std::to_string(data.defensiveCount) + " defensive block(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Manmade) != data.firedSignals.end())
        append(std::to_string(data.manmadeCount) + " built block(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Ore) != data.firedSignals.end())
        append(std::to_string(data.oreCount) + " ore(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Pattern) != data.firedSignals.end())
        append(std::to_string(data.patternCount) + " structural pattern(s)");
    if (std::find(data.firedSignals.begin(), data.firedSignals.end(), Signal::Geode) != data.firedSignals.end())
        append(std::to_string(data.amethystCount) + " amethyst block(s) (geode)");

    if (reason.empty()) return "No significant signals";
    return reason;
}

void BaseFinder::onRenderEvent(RenderEvent& event)
{
    if (!mRenderOverlay) return;

    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    renderChunks();
    updateHover(ImGui::GetIO().MousePos);
}

void BaseFinder::renderChunks()
{
    const float minScore = mMinScore.as<float>();
    const float opacity = mOpacity.as<float>();
    const float lineWidth = mChunkWidth.as<float>();
    const float height = mRenderHeight.as<float>();

    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const glm::vec3 playerPos = *player->getPos();
    const int playerY = static_cast<int>(std::floor(playerPos.y));

    // The highlight is drawn from the bottom of the world up to the player's
    // feet (plus the configured extra height), so it reads as a column
    // marker rather than a floating slab.
    const int baseY = blockSource->getBuildDepth();
    const int topY = playerY + static_cast<int>(height);

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    std::vector<std::tuple<std::pair<int, int>, ChunkData>> toRender;
    {
        std::lock_guard<std::mutex> lock(mChunkMutex);
        for (const auto& [pos, data] : mChunks)
        {
            if (data.score < minScore) continue;
            toRender.emplace_back(pos, data);
        }
    }

    for (const auto& [pos, data] : toRender)
    {
        const int cx = pos.first * 16;
        const int cz = pos.second * 16;

        // The four bottom corners and the four top corners of the chunk column.
        glm::vec3 bottom[4] = {
            glm::vec3(cx, baseY, cz),
            glm::vec3(cx + 16, baseY, cz),
            glm::vec3(cx + 16, baseY, cz + 16),
            glm::vec3(cx, baseY, cz + 16)
        };
        glm::vec3 top[4] = {
            glm::vec3(cx, topY, cz),
            glm::vec3(cx + 16, topY, cz),
            glm::vec3(cx + 16, topY, cz + 16),
            glm::vec3(cx, topY, cz + 16)
        };

        ImVec2 screenBottom[4];
        ImVec2 screenTop[4];
        bool valid = true;
        for (int i = 0; i < 4; i++)
        {
            if (!RenderUtils::worldToScreen(bottom[i], screenBottom[i])) { valid = false; break; }
            if (!RenderUtils::worldToScreen(top[i], screenTop[i])) { valid = false; break; }
        }
        if (!valid) continue;

        const Confidence confidence = confidenceFor(data.score);
        ImColor color = colorFor(confidence);
        color.Value.w = opacity;

        if (mRenderFill)
        {
            // Fill the column with a translucent quad. The four sides are
            // filled individually which gives a nice "volume" look.
            const int sides[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };
            for (const auto& side : sides)
            {
                ImVec2 p1 = screenBottom[side[0]];
                ImVec2 p2 = screenBottom[side[1]];
                ImVec2 p3 = screenTop[side[1]];
                ImVec2 p4 = screenTop[side[0]];
                const ImVec2 points[4] = { p1, p2, p3, p4 };
                drawList->AddConvexPolyFilled(points, 4, color);
            }
        }

        if (mRenderBorder)
        {
            // Bottom and top outlines.
            for (int i = 0; i < 4; i++)
            {
                int next = (i + 1) % 4;
                drawList->AddLine(screenBottom[i], screenBottom[next], color, lineWidth);
                drawList->AddLine(screenTop[i], screenTop[next], color, lineWidth);
            }
            // Vertical edges.
            for (int i = 0; i < 4; i++)
            {
                drawList->AddLine(screenBottom[i], screenTop[i], color, lineWidth);
            }
        }
    }
}

void BaseFinder::updateHover(const ImVec2& mousePos)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;

    // Find the highlighted chunk whose projected bounds contain the mouse.
    bool found = false;
    std::pair<int, int> hovered = { 0, 0 };
    ChunkData hoveredData;

    const glm::vec3 playerPos = *player->getPos();
    const int playerY = static_cast<int>(std::floor(playerPos.y));
    const int baseY = blockSource->getBuildDepth();
    const int topY = playerY + static_cast<int>(mRenderHeight.as<int>());

    std::vector<std::tuple<std::pair<int, int>, ChunkData>> candidates;
    {
        std::lock_guard<std::mutex> lock(mChunkMutex);
        for (const auto& [pos, data] : mChunks)
        {
            if (data.score < mMinScore.as<float>()) continue;
            candidates.emplace_back(pos, data);
        }
    }

    for (const auto& [pos, data] : candidates)
    {
        const int cx = pos.first * 16;
        const int cz = pos.second * 16;

        glm::vec3 corners[8] = {
            glm::vec3(cx, baseY, cz),
            glm::vec3(cx + 16, baseY, cz),
            glm::vec3(cx + 16, baseY, cz + 16),
            glm::vec3(cx, baseY, cz + 16),
            glm::vec3(cx, topY, cz),
            glm::vec3(cx + 16, topY, cz),
            glm::vec3(cx + 16, topY, cz + 16),
            glm::vec3(cx, topY, cz + 16)
        };

        ImVec2 screen[8];
        bool valid = true;
        for (int i = 0; i < 8; i++)
        {
            if (!RenderUtils::worldToScreen(corners[i], screen[i])) { valid = false; break; }
        }
        if (!valid) continue;

        // Point in polygon test on the top face (the top face is what the
        // player sees when looking down at the chunk).
        const ImVec2 poly[4] = { screen[4], screen[5], screen[6], screen[7] };
        bool inside = false;
        for (size_t i = 0, j = 3; i < 4; j = i++)
        {
            if (((poly[i].y > mousePos.y) != (poly[j].y > mousePos.y)) &&
                (mousePos.x < (poly[j].x - poly[i].x) * (mousePos.y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x))
            {
                inside = !inside;
            }
        }

        if (inside)
        {
            found = true;
            hovered = pos;
            hoveredData = data;
            break;
        }
    }

    if (!found)
    {
        if (mHovering)
        {
            mHovering = false;
            mHoverStart = {};
        }
        return;
    }

    if (!mHovering || hovered != mHoveredChunk)
    {
        mHovering = true;
        mHoveredChunk = hovered;
        mHoverStart = std::chrono::steady_clock::now();
    }

    if (!mShowTooltip) return;

    const auto delay = std::chrono::milliseconds(static_cast<int>(mTooltipDelay.as<int>()));
    if (std::chrono::steady_clock::now() - mHoverStart < delay) return;

    renderTooltip(hoveredData);
}

void BaseFinder::renderTooltip(const ChunkData& data)
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    const ImVec2 mouse = ImGui::GetIO().MousePos;

    const float textSize = 20.f;
    const float lineHeight = textSize + 5.f;
    const float padding = 10.f;

    const Confidence confidence = confidenceFor(data.score);
    const ImColor accent = colorFor(confidence);

    // ---- Build the lines of the panel ----
    std::vector<std::pair<std::string, ImColor>> lines;

    lines.emplace_back("Chunk " + std::to_string(data.chunkX) + ", " + std::to_string(data.chunkZ),
                        ImColor(1.f, 1.f, 1.f, 1.f));

    // The estimate is always explicitly labelled as an estimate.
    lines.emplace_back("Base likelihood: " + std::to_string(static_cast<int>(std::round(data.score))) +
                       "% (estimate, " + confidenceName(confidence) + " confidence)",
                       accent);

    lines.emplace_back("Reason: " + buildReason(data), ImColor(0.85f, 0.85f, 0.85f, 1.f));

    // Interesting counts.
    lines.emplace_back("Interesting blocks:", ImColor(0.7f, 0.7f, 0.7f, 1.f));

    auto addCount = [&](const std::string& label, int count, bool highlight = false) {
        if (count <= 0) return;
        lines.emplace_back("  " + label + ": " + std::to_string(count),
                           highlight ? accent : ImColor(0.9f, 0.9f, 0.9f, 1.f));
    };

    addCount("Chests / containers", data.containerCount, true);
    addCount("Activity blocks", data.activityCount, true);
    addCount("Amethyst blocks", data.amethystCount, true);
    addCount("Budding amethyst", data.buddingAmethystCount);
    addCount("Ores", data.oreCount, true);
    addCount("Built blocks", data.manmadeCount);
    addCount("Defensive blocks", data.defensiveCount);
    addCount("Structural patterns", data.patternCount, true);

    // The detected block types.
    if (!data.interestingBlocks.empty())
    {
        lines.emplace_back("Detected block types:", ImColor(0.7f, 0.7f, 0.7f, 1.f));
        for (const auto& [name, count] : data.interestingBlocks)
        {
            lines.emplace_back("  " + DonutSMP::prettifyBlockName(name) + " x" + std::to_string(count),
                               ImColor(0.85f, 0.85f, 0.85f, 1.f));
        }
    }

    // Detected structures / patterns.
    lines.emplace_back("Structures / patterns:", ImColor(0.7f, 0.7f, 0.7f, 1.f));
    if (data.patternCount > 0)
    {
        lines.emplace_back("  " + std::to_string(data.patternCount) + " rectangular run(s) of identical blocks",
                           ImColor(0.9f, 0.9f, 0.9f, 1.f));
    }
    else
    {
        lines.emplace_back("  None detected", ImColor(0.6f, 0.6f, 0.6f, 1.f));
    }

    // Activity indicators. The game does not expose a per-chunk "who is
    // building here" list, so this is derived from the blocks that only make
    // sense when a player is actively using them.
    lines.emplace_back("Activity indicators:", ImColor(0.7f, 0.7f, 0.7f, 1.f));
    if (data.activityCount > 0)
    {
        lines.emplace_back("  " + std::to_string(data.activityCount) + " work block(s) in use",
                           ImColor(0.9f, 0.9f, 0.9f, 1.f));
    }
    if (data.buddingAmethystCount > 0)
    {
        lines.emplace_back("  Geode is still growing (budding amethyst present)",
                           ImColor(0.9f, 0.9f, 0.9f, 1.f));
    }
    if (data.activityCount == 0 && data.buddingAmethystCount == 0)
    {
        lines.emplace_back("  No live activity data available for this chunk",
                           ImColor(0.6f, 0.6f, 0.6f, 1.f));
    }

    // ---- Measure and draw ----
    FontHelper::pushPrefFont(false, false, true);
    const ImFont* font = ImGui::GetFont();
    float maxWidth = 0.f;
    for (const auto& [text, color] : lines)
    {
        maxWidth = std::max(maxWidth, font->CalcTextSizeA(textSize, FLT_MAX, -1, text.c_str()).x);
    }
    ImGui::PopFont();

    const float panelWidth = maxWidth + padding * 2.f;
    const float panelHeight = static_cast<float>(lines.size()) * lineHeight + padding * 2.f;

    // Keep the panel on screen.
    ImVec2 panelPos(mouse.x + 18.f, mouse.y + 18.f);
    const ImVec2 screen = ImRenderUtils::getScreenSize();
    if (panelPos.x + panelWidth > screen.x - 8.f) panelPos.x = mouse.x - panelWidth - 18.f;
    if (panelPos.y + panelHeight > screen.y - 8.f) panelPos.y = screen.y - panelHeight - 8.f;
    if (panelPos.x < 8.f) panelPos.x = 8.f;
    if (panelPos.y < 8.f) panelPos.y = 8.f;

    // Background.
    drawList->AddRectFilled(panelPos, ImVec2(panelPos.x + panelWidth, panelPos.y + panelHeight),
                            IM_COL32(16, 16, 20, 235), 6.f);
    drawList->AddRect(panelPos, ImVec2(panelPos.x + panelWidth, panelPos.y + panelHeight),
                      IM_COL32(accent.Value.x * 255.f, accent.Value.y * 255.f, accent.Value.z * 255.f, 140), 6.f, 0, 1.f);

    // Accent bar on the left.
    drawList->AddRectFilled(panelPos, ImVec2(panelPos.x + 3.f, panelPos.y + panelHeight),
                            accent, 6.f);

    FontHelper::pushPrefFont(false, false, true);
    float y = panelPos.y + padding;
    for (const auto& [text, color] : lines)
    {
        drawList->AddText(font, textSize, ImVec2(panelPos.x + padding, y), color, text.c_str());
        y += lineHeight;
    }
    ImGui::PopFont();
}

void BaseFinder::onBlockChangedEvent(BlockChangedEvent& event)
{
    // A block was placed or broken. Mark the chunk it belongs to as dirty so
    // that it gets re-scanned and the highlight updates.
    const BlockPos& pos = event.getBlockPos();
    const std::pair<int, int> chunk = { pos.x >> 4, pos.z >> 4 };

    std::lock_guard<std::mutex> lock(mChunkMutex);
    if (std::find(mDirtyChunks.begin(), mDirtyChunks.end(), chunk) == mDirtyChunks.end())
    {
        mDirtyChunks.push_back(chunk);
    }

    // Keep the dirty list from growing without bound.
    if (mDirtyChunks.size() > 256)
    {
        mDirtyChunks.erase(mDirtyChunks.begin(), mDirtyChunks.begin() + 128);
    }
}

std::vector<BaseFinder::ChunkSummary> BaseFinder::getChunkSummaries() const
{
    std::vector<ChunkSummary> summaries;
    std::lock_guard<std::mutex> lock(mChunkMutex);
    summaries.reserve(mChunks.size());
    for (const auto& [pos, data] : mChunks)
    {
        ChunkSummary summary;
        summary.chunkX = data.chunkX;
        summary.chunkZ = data.chunkZ;
        summary.score = data.score;
        summary.containerCount = data.containerCount;
        summary.activityCount = data.activityCount;
        summary.defensiveCount = data.defensiveCount;
        summary.oreCount = data.oreCount;
        summary.patternCount = data.patternCount;
        summaries.push_back(summary);
    }
    return summaries;
}
