//
// AuraLB - DonutSMP
//
// SpawnerESP implementation.
//

#include "SpawnerESP.hpp"
#include "DonutSMPWorld.hpp"
#include "DonutSMPUtils.hpp"

#include <algorithm>
#include <cmath>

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
    constexpr int SpawnerESPMaxRange = 128;

    // How far around a spawner the farm blocks are looked for.
    constexpr int FarmRadius = 6;

    // How far below a spawner the platform blocks are looked for.
    constexpr int PlatformDepth = 3;
}

void SpawnerESP::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &SpawnerESP::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &SpawnerESP::onRenderEvent>(this);

    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        mEntries.clear();
    }
}

void SpawnerESP::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &SpawnerESP::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &SpawnerESP::onRenderEvent>(this);

    std::lock_guard<std::mutex> lock(mEntryMutex);
    mEntries.clear();
}

void SpawnerESP::onBaseTickEvent(BaseTickEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const glm::vec3 playerPos = *player->getPos();
    const float range = mRange.as<float>();

    // Update the distances and drop the entries that went out of range.
    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        for (auto& entry : mEntries)
        {
            entry.distance = glm::distance(glm::vec3(entry.pos), playerPos);
        }
        mEntries.erase(std::remove_if(mEntries.begin(), mEntries.end(),
                                      [&](const Entry& e) { return e.distance > range; }),
                       mEntries.end());
    }

    const auto now = std::chrono::steady_clock::now();
    const auto interval = std::chrono::milliseconds(static_cast<int>(mScanInterval.as<int>()));
    if (now - mLastScan < interval) return;
    mLastScan = now;

    scan();
}

void SpawnerESP::scan()
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const glm::vec3 playerPos = *player->getPos();
    const glm::ivec3 center(static_cast<int>(std::floor(playerPos.x)),
                            static_cast<int>(std::floor(playerPos.y)),
                            static_cast<int>(std::floor(playerPos.z)));

    const int radius = std::min(SpawnerESPMaxRange, static_cast<int>(mRange.as<int>()));

    // --- Step 1: find the spawners ---
    std::vector<glm::ivec3> spawners;
    if (mShowSpawners || mShowPlatformBlocks || mShowFarmBlocks)
    {
        const int minY = blockSource->getBuildDepth();
        const int maxY = blockSource->getBuildHeight();

        for (int dx = -radius; dx <= radius; dx++)
        {
            for (int dz = -radius; dz <= radius; dz++)
            {
                if (dx * dx + dz * dz > radius * radius) continue;

                for (int dy = -radius; dy <= radius; dy++)
                {
                    const glm::ivec3 pos(center.x + dx, center.y + dy, center.z + dz);
                    if (pos.y < minY || pos.y >= maxY) continue;

                    const Block* block = blockSource->getBlock(pos);
                    if (!block || !block->mLegacy) continue;
                    if (block->mLegacy->getBlockId() == 0) continue;

                    std::string name = block->mLegacy->mName;
                    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                        return static_cast<char>(std::tolower(c));
                    });
                    if (!DonutSMP::isSpawnerName(name)) continue;

                    spawners.push_back(pos);
                }
            }
        }
    }

    std::vector<Entry> found;

    // --- Step 2: the spawners themselves ---
    for (const auto& spawnerPos : spawners)
    {
        if (mShowSpawners)
        {
            Entry entry;
            entry.pos = spawnerPos;
            entry.name = "mob_spawner";
            entry.kind = EntryKind::Spawner;
            entry.distance = glm::distance(glm::vec3(spawnerPos), playerPos);
            entry.spawnerPos = spawnerPos;
            found.push_back(std::move(entry));
        }

        // --- Step 3: the platform under the spawner ---
        // A spawner is normally placed on a block or a small platform, so the
        // blocks directly below it are marked as the platform.
        if (mShowPlatformBlocks)
        {
            for (int i = 1; i <= PlatformDepth; i++)
            {
                const glm::ivec3 below(spawnerPos.x, spawnerPos.y - i, spawnerPos.z);
                if (below.y < blockSource->getBuildDepth()) break;

                const Block* block = blockSource->getBlock(below);
                if (!block || !block->mLegacy) break;
                if (block->mLegacy->getBlockId() == 0) break;

                std::string name = block->mLegacy->mName;
                std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });

                Entry entry;
                entry.pos = below;
                entry.name = name;
                entry.kind = EntryKind::Platform;
                entry.distance = glm::distance(glm::vec3(below), playerPos);
                entry.spawnerPos = spawnerPos;
                found.push_back(std::move(entry));
            }
        }

        // --- Step 4: the farm blocks around the spawner ---
        // These are the blocks that a mob farm is usually built out of. They
        // are the same block types FarmDetector looks for, so a spawner that
        // sits inside a farm gets its surroundings marked as well.
        if (mShowFarmBlocks)
        {
            for (int dx = -FarmRadius; dx <= FarmRadius; dx++)
            {
                for (int dy = -FarmRadius; dy <= FarmRadius; dy++)
                {
                    for (int dz = -FarmRadius; dz <= FarmRadius; dz++)
                    {
                        const glm::ivec3 pos(spawnerPos.x + dx, spawnerPos.y + dy, spawnerPos.z + dz);
                        if (pos.y < blockSource->getBuildDepth() || pos.y >= blockSource->getBuildHeight()) continue;

                        const Block* block = blockSource->getBlock(pos);
                        if (!block || !block->mLegacy) continue;
                        if (block->mLegacy->getBlockId() == 0) continue;

                        std::string name = block->mLegacy->mName;
                        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                            return static_cast<char>(std::tolower(c));
                        });

                        const auto component = DonutSMP::classifyFarmComponent(name);
                        if (component == DonutSMP::FarmComponent::Other) continue;
                        // The spawner itself is already handled above.
                        if (component == DonutSMP::FarmComponent::MobSpawner) continue;

                        Entry entry;
                        entry.pos = pos;
                        entry.name = name;
                        entry.kind = EntryKind::Farm;
                        entry.distance = glm::distance(glm::vec3(pos), playerPos);
                        entry.spawnerPos = spawnerPos;
                        found.push_back(std::move(entry));
                    }
                }
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        // Replace the entries that are still around, and add the new ones.
        for (const auto& entry : found)
        {
            bool exists = false;
            for (auto& existing : mEntries)
            {
                if (existing.pos == entry.pos)
                {
                    existing = entry;
                    exists = true;
                    break;
                }
            }
            if (!exists) mEntries.push_back(entry);
        }
    }
}

void SpawnerESP::onRenderEvent(RenderEvent& event)
{
    if (!mRenderBoxes && !mRenderFilled && !mShowInfo) return;

    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    renderEntries();
}

void SpawnerESP::renderEntries()
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    const float thickness = mOutlineThickness.as<float>();
    const float opacity = mOpacity.as<float>();

    std::vector<Entry> snapshot;
    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        snapshot = mEntries;
    }

    // The mouse is used to detect the hovered spawner for the info panel.
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    bool hoveredSpawner = false;
    Entry hoveredEntry;

    // The closest spawners are labelled first, so that the limit keeps the
    // ones that matter.
    std::vector<Entry> sorted = snapshot;
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const Entry& a, const Entry& b) { return a.distance < b.distance; });

    const int maxLabels = static_cast<int>(mMaxLabels.as<int>());
    const float labelDistance = mLabelDistance.as<float>();
    int labelsDrawn = 0;

    for (const auto& entry : sorted)
    {
        const glm::vec3 minPos(entry.pos.x, entry.pos.y, entry.pos.z);
        const glm::vec3 maxPos(entry.pos.x + 1.f, entry.pos.y + 1.f, entry.pos.z + 1.f);

        ImVec2 screenMin;
        ImVec2 screenMax;
        if (!RenderUtils::worldToScreen(minPos, screenMin)) continue;
        if (!RenderUtils::worldToScreen(maxPos, screenMax)) continue;

        ImColor color;
        switch (entry.kind)
        {
        case EntryKind::Spawner: color = mColorSpawner.getAsImColor(); break;
        case EntryKind::Platform: color = mColorPlatform.getAsImColor(); break;
        case EntryKind::Farm:
        default: color = mColorFarm.getAsImColor(); break;
        }
        color.Value.w = opacity;

        if (mRenderFilled)
        {
            drawList->AddRectFilled(screenMin, screenMax, color);
        }

        if (mRenderBoxes)
        {
            drawList->AddRect(screenMin, screenMax, color, 0.f, 0, thickness);
        }

        // The label is only drawn for the spawner itself, the rest would be
        // far too noisy.
        if (entry.kind != EntryKind::Spawner) continue;

        // Only a limited number of labels, and only for the close ones.
        if (maxLabels > 0 && labelsDrawn >= maxLabels) continue;
        if (mHideFarLabels.mValue && entry.distance > labelDistance) continue;

        std::string label = "Mob Spawner";
        if (mShowDistance)
        {
            label += " " + std::to_string(static_cast<int>(entry.distance)) + "m";
        }
        if (mShowCoordinates)
        {
            label += "\n" + std::to_string(entry.pos.x) + ", " + std::to_string(entry.pos.y) + ", " + std::to_string(entry.pos.z);
        }

        FontHelper::pushPrefFont(true, false, true);
        ImFont* font = ImGui::GetFont();
        const ImVec2 textSize = font->CalcTextSizeA(20.f, FLT_MAX, -1, label.c_str());
        const float centerX = (screenMin.x + screenMax.x) * 0.5f;
        const float topY = std::min(screenMin.y, screenMax.y);
        const ImVec2 textPos(centerX - textSize.x * 0.5f, topY - textSize.y - 4.f);

        drawList->AddRectFilled(
            ImVec2(textPos.x - 3.f, textPos.y - 2.f),
            ImVec2(textPos.x + textSize.x + 3.f, textPos.y + textSize.y + 2.f),
            IM_COL32(0, 0, 0, 110), 3.f);
        drawList->AddText(font, 20.f, textPos, color, label.c_str());
        ImGui::PopFont();

        labelsDrawn++;

        // Check whether the mouse is over this spawner.
        if (mouse.x >= screenMin.x && mouse.x <= screenMax.x &&
            mouse.y >= screenMin.y && mouse.y <= screenMax.y)
        {
            hoveredSpawner = true;
            hoveredEntry = entry;
        }
    }

    if (mShowInfo && hoveredSpawner)
    {
        renderTooltip(hoveredEntry);
    }
}

void SpawnerESP::renderTooltip(const Entry& entry)
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    const ImVec2 mouse = ImGui::GetIO().MousePos;

    const float textSize = 20.f;
    const float lineHeight = textSize + 5.f;
    const float padding = 10.f;

    const ImColor accent = mColorSpawner.getAsImColor();

    std::vector<std::pair<std::string, ImColor>> lines;

    lines.emplace_back("Mob Spawner", accent);
    lines.emplace_back("Position: " + std::to_string(entry.pos.x) + ", " +
                       std::to_string(entry.pos.y) + ", " + std::to_string(entry.pos.z),
                       ImColor(1.f, 1.f, 1.f, 1.f));
    lines.emplace_back("Distance: " + std::to_string(static_cast<int>(entry.distance)) + "m",
                       ImColor(0.85f, 0.85f, 0.85f, 1.f));

    // Be explicit about what cannot be read. The mob type of a spawner is
    // stored in server side block entity data which this client has no access
    // to, so it is not guessed.
    lines.emplace_back("Mob type: not readable by the client", ImColor(0.6f, 0.6f, 0.6f, 1.f));
    lines.emplace_back("(it lives in server side block data)", ImColor(0.55f, 0.55f, 0.55f, 1.f));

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
