//
// AuraLB - DonutSMP
//
// FarmDetector implementation.
//

#include "FarmDetector.hpp"
#include "DonutSMPWorld.hpp"
#include "DonutSMPUtils.hpp"
#include "BaseFinder.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    constexpr int FarmDetectorMaxRange = 96;

    // A farm component is only counted when there is at least this many of it
    // in the chunk, so a single stray hopper does not become a "farm".
    constexpr int MinComponentCount = 2;

    // The number of distinct components a chunk needs before a farm is
    // reported at all.
    constexpr int MinDistinctComponents = 2;
}

void FarmDetector::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &FarmDetector::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &FarmDetector::onRenderEvent>(this);

    {
        std::lock_guard<std::mutex> lock(mFarmMutex);
        mFarms.clear();
    }
    mHasScanTarget = false;
    mScanIndex = 0;
}

void FarmDetector::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &FarmDetector::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &FarmDetector::onRenderEvent>(this);

    std::lock_guard<std::mutex> lock(mFarmMutex);
    mFarms.clear();
    mHasScanTarget = false;
}

void FarmDetector::onBaseTickEvent(BaseTickEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const auto now = std::chrono::steady_clock::now();
    const auto interval = std::chrono::milliseconds(static_cast<int>(mScanInterval.as<int>()));
    if (now - mLastScan < interval) return;
    mLastScan = now;

    scan();
}

void FarmDetector::advanceScanCursor(int playerChunkX, int playerChunkZ, int radius)
{
    const int width = radius * 2 + 1;
    const int totalChunks = width * width;

    mScanIndex++;
    if (mScanIndex >= totalChunks)
    {
        // The whole area was walked, start over from the middle.
        mScanIndex = 0;
        mScanChunkX = playerChunkX;
        mScanChunkZ = playerChunkZ;
        return;
    }

    // Walk the area in rows, from the middle outwards.
    const int row = mScanIndex / width;
    const int col = mScanIndex % width;
    const int offsetX = col - radius;
    const int offsetZ = (row % 2 == 0) ? (row - radius) : (radius - row);

    mScanChunkX = playerChunkX + offsetX;
    mScanChunkZ = playerChunkZ + offsetZ;
}

void FarmDetector::scan()
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const glm::vec3 playerPos = *player->getPos();
    const int playerChunkX = static_cast<int>(std::floor(playerPos.x)) >> 4;
    const int playerChunkZ = static_cast<int>(std::floor(playerPos.z)) >> 4;

    const int radius = std::min(FarmDetectorMaxRange, static_cast<int>(mRange.as<int>())) >> 4;

    // Walk the chunks around the player one at a time. Only the chunks that
    // are actually loaded can be scanned, so the scan simply skips the ones
    // the client does not have.
    if (!mHasScanTarget)
    {
        mScanChunkX = playerChunkX;
        mScanChunkZ = playerChunkZ;
        mHasScanTarget = true;
    }

    // The scan walks the chunks of the area in a spiral-like order, one chunk
    // per scan interval. `mScanIndex` is the position inside that walk.
    const int width = radius * 2 + 1;
    const int totalChunks = width * width;

    const int dx = mScanChunkX - playerChunkX;
    const int dz = mScanChunkZ - playerChunkZ;
    if (dx * dx + dz * dz > radius * radius)
    {
        // This chunk is outside of the round scan area, move on to the next
        // one without scanning it.
        advanceScanCursor(playerChunkX, playerChunkZ, radius);
        return;
    }

    const int chunkX = mScanChunkX;
    const int chunkZ = mScanChunkZ;

    advanceScanCursor(playerChunkX, playerChunkZ, radius);

    // --- Collect the farm components of this chunk ---
    const int minY = blockSource->getBuildDepth();
    const int maxY = blockSource->getBuildHeight();
    const int baseX = chunkX * 16;
    const int baseZ = chunkZ * 16;

    std::map<int, int> components;
    std::vector<glm::ivec3> componentPositions;
    int analysed = 0;
    bool hasCrops = false;
    bool hasSpawner = false;

    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            for (int y = minY; y < maxY; y++)
            {
                const glm::ivec3 pos(baseX + x, y, baseZ + z);
                const Block* block = blockSource->getBlock(pos);
                if (!block || !block->mLegacy) continue;
                if (block->mLegacy->getBlockId() == 0) continue;

                analysed++;

                std::string name = block->mLegacy->mName;
                std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                if (name.empty()) continue;

                const auto component = DonutSMP::classifyFarmComponent(name);
                if (component == DonutSMP::FarmComponent::Other) continue;

                components[static_cast<int>(component)]++;
                componentPositions.push_back(pos);

                if (component == DonutSMP::FarmComponent::Crops) hasCrops = true;
                if (component == DonutSMP::FarmComponent::MobSpawner) hasSpawner = true;
            }
        }
    }

    if (components.empty()) return;

    // --- Filter out the components that are too rare to mean anything ---
    std::map<int, int> significant;
    for (const auto& [component, count] : components)
    {
        if (count >= MinComponentCount) significant[component] = count;
    }

    const int distinct = static_cast<int>(significant.size());
    if (distinct < MinDistinctComponents) return;

    // --- Estimate the type and score the confidence ---
    bool isCropFarm = false;
    bool isMobFarm = false;
    const FarmType type = estimateType(significant, isCropFarm, isMobFarm);
    if (!isTypeEnabled(type)) return;

    const float confidence = computeConfidence(significant);

    FarmSite site;
    site.chunkX = chunkX;
    site.chunkZ = chunkZ;
    site.components = significant;
    site.distinctComponents = distinct;
    site.analysedBlocks = analysed;
    site.type = type;
    site.confidence = confidence;
    site.blockPositions = componentPositions;

    // The centre of the detected components, which is used as the centre of
    // the highlight.
    if (!componentPositions.empty())
    {
        glm::ivec3 sum(0, 0, 0);
        for (const auto& pos : componentPositions)
        {
            sum += pos;
        }
        site.center = sum / static_cast<int>(componentPositions.size());
    }
    else
    {
        site.center = glm::ivec3(baseX, minY, baseZ);
    }

    std::lock_guard<std::mutex> lock(mFarmMutex);

    // Replace the entry for this chunk if we already have one.
    for (auto& existing : mFarms)
    {
        if (existing.chunkX == chunkX && existing.chunkZ == chunkZ)
        {
            existing = std::move(site);
            return;
        }
    }
    mFarms.push_back(std::move(site));
}

FarmDetector::FarmType FarmDetector::estimateType(const std::map<int, int>& components,
                                                   bool& isCropFarm,
                                                   bool& isMobFarm) const
{
    using FC = DonutSMP::FarmComponent;

    const int hoppers = components.count(static_cast<int>(FC::Hopper)) ? components.at(static_cast<int>(FC::Hopper)) : 0;
    const int chests = components.count(static_cast<int>(FC::Chest)) ? components.at(static_cast<int>(FC::Chest)) : 0;
    const int water = components.count(static_cast<int>(FC::Water)) ? components.at(static_cast<int>(FC::Water)) : 0;
    const int pistons = components.count(static_cast<int>(FC::Piston)) ? components.at(static_cast<int>(FC::Piston)) : 0;
    const int observers = components.count(static_cast<int>(FC::Observer)) ? components.at(static_cast<int>(FC::Observer)) : 0;
    const int dispensers = components.count(static_cast<int>(FC::Dispenser)) ? components.at(static_cast<int>(FC::Dispenser)) : 0;
    const int redstone = components.count(static_cast<int>(FC::Redstone)) ? components.at(static_cast<int>(FC::Redstone)) : 0;
    const int crops = components.count(static_cast<int>(FC::Crops)) ? components.at(static_cast<int>(FC::Crops)) : 0;
    const int spawners = components.count(static_cast<int>(FC::MobSpawner)) ? components.at(static_cast<int>(FC::MobSpawner)) : 0;

    isCropFarm = crops >= 8;
    isMobFarm = spawners > 0;

    // The order matters: the more specific combinations are checked first.
    if (spawners > 0 && (pistons > 0 || observers > 0 || water > 0))
    {
        return FarmType::MobFarm;
    }
    if (hoppers >= 2 && chests >= 1)
    {
        return FarmType::HopperChain;
    }
    if (observers > 0 && pistons > 0)
    {
        return FarmType::PistonFarm;
    }
    if (water > 0 && chests >= 1)
    {
        return FarmType::WaterFarm;
    }
    if (dispensers >= 1 && (redstone > 0 || chests >= 1))
    {
        return FarmType::StorageFarm;
    }
    if (isCropFarm)
    {
        return FarmType::CropFarm;
    }
    if (chests >= 3)
    {
        return FarmType::StorageFarm;
    }
    return FarmType::Unknown;
}

float FarmDetector::computeConfidence(const std::map<int, int>& components) const
{
    // The confidence is built from how many *different* kinds of component
    // were found and how many of each. A single kind of component is never
    // enough on its own.
    using FC = DonutSMP::FarmComponent;

    float score = 0.f;

    const int hoppers = components.count(static_cast<int>(FC::Hopper)) ? components.at(static_cast<int>(FC::Hopper)) : 0;
    const int chests = components.count(static_cast<int>(FC::Chest)) ? components.at(static_cast<int>(FC::Chest)) : 0;
    const int water = components.count(static_cast<int>(FC::Water)) ? components.at(static_cast<int>(FC::Water)) : 0;
    const int pistons = components.count(static_cast<int>(FC::Piston)) ? components.at(static_cast<int>(FC::Piston)) : 0;
    const int observers = components.count(static_cast<int>(FC::Observer)) ? components.at(static_cast<int>(FC::Observer)) : 0;
    const int dispensers = components.count(static_cast<int>(FC::Dispenser)) ? components.at(static_cast<int>(FC::Dispenser)) : 0;
    const int redstone = components.count(static_cast<int>(FC::Redstone)) ? components.at(static_cast<int>(FC::Redstone)) : 0;
    const int crops = components.count(static_cast<int>(FC::Crops)) ? components.at(static_cast<int>(FC::Crops)) : 0;
    const int spawners = components.count(static_cast<int>(FC::MobSpawner)) ? components.at(static_cast<int>(FC::MobSpawner)) : 0;

    if (hoppers >= 2 && chests >= 1) score += 32.f;
    if (observers > 0 && pistons > 0) score += 30.f;
    if (water > 0 && chests >= 1) score += 20.f;
    if (spawners > 0) score += 24.f;
    if (crops >= 8) score += 18.f;
    if (dispensers > 0) score += 12.f;
    if (redstone > 0) score += 10.f;
    if (chests >= 3) score += 14.f;

    // More of the same component raises the confidence a little, but never on
    // its own.
    score += std::min(12.f, static_cast<float>(components.size() - 1) * 4.f);

    return std::min(100.f, score);
}

bool FarmDetector::isTypeEnabled(FarmType type) const
{
    switch (type)
    {
    case FarmType::HopperChain: return mDetectHopperChains.mValue;
    case FarmType::MobFarm: return mDetectMobFarms.mValue;
    case FarmType::CropFarm: return mDetectCropFarms.mValue;
    case FarmType::WaterFarm: return mDetectWaterFarms.mValue;
    case FarmType::PistonFarm: return mDetectPistonFarms.mValue;
    case FarmType::StorageFarm: return mDetectStorageFarms.mValue;
    case FarmType::Unknown:
    default: return true;
    }
}

ImColor FarmDetector::colorFor(FarmType type) const
{
    switch (type)
    {
    case FarmType::HopperChain: return mColorHopperFarm.getAsImColor();
    case FarmType::MobFarm: return mColorMobFarm.getAsImColor();
    case FarmType::CropFarm: return mColorCropFarm.getAsImColor();
    case FarmType::WaterFarm: return mColorWaterFarm.getAsImColor();
    case FarmType::PistonFarm: return mColorPistonFarm.getAsImColor();
    case FarmType::StorageFarm: return mColorStorageFarm.getAsImColor();
    case FarmType::Unknown:
    default: return mColorUnknown.getAsImColor();
    }
}

const char* FarmDetector::typeName(FarmType type) const
{
    switch (type)
    {
    case FarmType::HopperChain: return "Hopper Chain";
    case FarmType::MobFarm: return "Mob Farm";
    case FarmType::CropFarm: return "Crop Farm";
    case FarmType::WaterFarm: return "Water Farm";
    case FarmType::PistonFarm: return "Piston Farm";
    case FarmType::StorageFarm: return "Storage Farm";
    case FarmType::Unknown:
    default: return "Unknown";
    }
}

void FarmDetector::onRenderEvent(RenderEvent& event)
{
    if (!mRenderOverlay) return;

    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    renderFarms();

    // Show the details of the farm the mouse is over.
    if (!mShowComponents) return;

    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const float minConfidence = mMinConfidence.as<float>();

    std::vector<FarmSite> snapshot;
    {
        std::lock_guard<std::mutex> lock(mFarmMutex);
        snapshot = mFarms;
    }

    for (const auto& site : snapshot)
    {
        if (site.confidence < minConfidence) continue;

        // The highlight covers the whole chunk, so hovering anywhere on the
        // chunk column counts as hovering the farm.
        const int cx = site.chunkX * 16;
        const int cz = site.chunkZ * 16;

        glm::vec3 corners[8] = {
            glm::vec3(cx, blockSource->getBuildDepth(), cz),
            glm::vec3(cx + 16, blockSource->getBuildDepth(), cz),
            glm::vec3(cx + 16, blockSource->getBuildDepth(), cz + 16),
            glm::vec3(cx, blockSource->getBuildDepth(), cz + 16),
            glm::vec3(cx, site.center.y, cz),
            glm::vec3(cx + 16, site.center.y, cz),
            glm::vec3(cx + 16, site.center.y, cz + 16),
            glm::vec3(cx, site.center.y, cz + 16)
        };

        ImVec2 screen[8];
        bool valid = true;
        for (int i = 0; i < 8; i++)
        {
            if (!RenderUtils::worldToScreen(corners[i], screen[i])) { valid = false; break; }
        }
        if (!valid) continue;

        // Point in polygon test on the top face.
        const ImVec2 poly[4] = { screen[4], screen[5], screen[6], screen[7] };
        bool inside = false;
        for (size_t i = 0, j = 3; i < 4; j = i++)
        {
            if (((poly[i].y > mouse.y) != (poly[j].y > mouse.y)) &&
                (mouse.x < (poly[j].x - poly[i].x) * (mouse.y - poly[i].y) / (poly[j].y - poly[i].y) + poly[i].x))
            {
                inside = !inside;
            }
        }

        if (inside)
        {
            renderTooltip(site);
            break;
        }
    }
}

void FarmDetector::renderFarms()
{
    const float minConfidence = mMinConfidence.as<float>();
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
    const int baseY = blockSource->getBuildDepth();
    const int topY = playerY + static_cast<int>(height);

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    std::vector<FarmSite> snapshot;
    {
        std::lock_guard<std::mutex> lock(mFarmMutex);
        snapshot = mFarms;
    }

    for (const auto& site : snapshot)
    {
        if (site.confidence < minConfidence) continue;

        // The highlight covers the chunk the farm was found in.
        const int cx = site.chunkX * 16;
        const int cz = site.chunkZ * 16;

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

        ImColor color = colorFor(site.type);
        color.Value.w = opacity;

        if (mRenderFill)
        {
            const int sides[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };
            for (const auto& side : sides)
            {
                const ImVec2 points[4] = {
                    screenBottom[side[0]], screenBottom[side[1]],
                    screenTop[side[1]], screenTop[side[0]]
                };
                drawList->AddConvexPolyFilled(points, 4, color);
            }
        }

        if (mRenderBorder)
        {
            for (int i = 0; i < 4; i++)
            {
                const int next = (i + 1) % 4;
                drawList->AddLine(screenBottom[i], screenBottom[next], color, lineWidth);
                drawList->AddLine(screenTop[i], screenTop[next], color, lineWidth);
                drawList->AddLine(screenBottom[i], screenTop[i], color, lineWidth);
            }
        }
    }
}

void FarmDetector::renderTooltip(const FarmSite& site)
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    const ImVec2 mouse = ImGui::GetIO().MousePos;

    const float textSize = 20.f;
    const float lineHeight = textSize + 5.f;
    const float padding = 10.f;

    const ImColor accent = colorFor(site.type);

    std::vector<std::pair<std::string, ImColor>> lines;

    // The farm type is an ESTIMATE, the components below are facts. The panel
    // makes that difference explicit.
    lines.emplace_back("Estimated farm type: " + std::string(typeName(site.type)),
                        accent);

    if (mShowConfidence)
    {
        lines.emplace_back("Confidence: " + std::to_string(static_cast<int>(std::round(site.confidence))) +
                           "% (estimate)", accent);
    }

    if (mShowCoordinates)
    {
        lines.emplace_back("Chunk " + std::to_string(site.chunkX) + ", " + std::to_string(site.chunkZ),
                            ImColor(1.f, 1.f, 1.f, 1.f));
        lines.emplace_back("Centre block: " + std::to_string(site.center.x) + ", " +
                           std::to_string(site.center.y) + ", " + std::to_string(site.center.z),
                           ImColor(0.85f, 0.85f, 0.85f, 1.f));
    }

    if (mShowComponents)
    {
        lines.emplace_back("Detected components:", ImColor(0.7f, 0.7f, 0.7f, 1.f));
        for (const auto& [component, count] : site.components)
        {
            lines.emplace_back("  " + std::string(DonutSMP::farmComponentName(static_cast<DonutSMP::FarmComponent>(component))) +
                               " x" + std::to_string(count),
                               ImColor(0.9f, 0.9f, 0.9f, 1.f));
        }
    }

    // The limitation is stated in the panel itself.
    lines.emplace_back("Only loaded blocks were analysed.", ImColor(0.6f, 0.6f, 0.6f, 1.f));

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

    ImVec2 panelPos(mouse.x + 18.f, mouse.y + 18.f);
    const ImVec2 screen = ImRenderUtils::getScreenSize();
    if (panelPos.x + panelWidth > screen.x - 8.f) panelPos.x = mouse.x - panelWidth - 18.f;
    if (panelPos.y + panelHeight > screen.y - 8.f) panelPos.y = screen.y - panelHeight - 8.f;
    if (panelPos.x < 8.f) panelPos.x = 8.f;
    if (panelPos.y < 8.f) panelPos.y = 8.f;

    drawList->AddRectFilled(panelPos, ImVec2(panelPos.x + panelWidth, panelPos.y + panelHeight),
                            IM_COL32(16, 16, 20, 235), 6.f);
    drawList->AddRect(panelPos, ImVec2(panelPos.x + panelWidth, panelPos.y + panelHeight),
                      IM_COL32(accent.Value.x * 255.f, accent.Value.y * 255.f, accent.Value.z * 255.f, 140), 6.f, 0, 1.f);
    drawList->AddRectFilled(panelPos, ImVec2(panelPos.x + 3.f, panelPos.y + panelHeight), accent, 6.f);

    FontHelper::pushPrefFont(false, false, true);
    float y = panelPos.y + padding;
    for (const auto& [text, color] : lines)
    {
        drawList->AddText(font, textSize, ImVec2(panelPos.x + padding, y), color, text.c_str());
        y += lineHeight;
    }
    ImGui::PopFont();
}
