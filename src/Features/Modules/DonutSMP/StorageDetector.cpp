//
// AuraLB - DonutSMP
//
// StorageDetector implementation.
//

#include "StorageDetector.hpp"
#include "DonutSMPWorld.hpp"
#include "DonutSMPUtils.hpp"

#include <algorithm>
#include <cmath>

#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    // How many Y layers are scanned per tick. Keeping this small means the
    // scan spreads over several ticks instead of freezing for one frame.
    constexpr int ScanBandSize = 4;

    // The largest radius we ever scan in one direction.
    constexpr int StorageDetectorMaxRange = 64;
}

void StorageDetector::onEnable()
{
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &StorageDetector::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &StorageDetector::onRenderEvent>(this);

    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        mEntries.clear();
    }
    mScanY = 0;
    mHasScanStart = false;
}

void StorageDetector::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &StorageDetector::onBaseTickEvent>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &StorageDetector::onRenderEvent>(this);

    std::lock_guard<std::mutex> lock(mEntryMutex);
    mEntries.clear();
}

void StorageDetector::onBaseTickEvent(BaseTickEvent& event)
{
    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    const auto now = std::chrono::steady_clock::now();
    const auto interval = std::chrono::milliseconds(static_cast<int>(mScanInterval.as<int>()));

    // Update the distance of the existing entries every tick so the display
    // stays accurate while walking around, and drop the ones that went out of
    // range.
    const glm::vec3 playerPos = *player->getPos();
    const float range = mRange.as<float>();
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

    if (now - mLastScan < interval) return;
    mLastScan = now;

    scan();
}

void StorageDetector::scan()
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

    const int radius = std::min(StorageDetectorMaxRange, static_cast<int>(mRange.as<int>()));
    const int minY = blockSource->getBuildDepth();
    const int maxY = blockSource->getBuildHeight();

    // Start the band scan at the height of the player so the first results
    // are the ones that matter the most, and walk from there.
    if (!mHasScanStart)
    {
        mScanY = std::clamp(center.y - radius, minY, std::max(minY, maxY - 1));
        mHasScanStart = true;
    }

    // Scan a horizontal slab of the world around the player. The slab is
    // `ScanBandSize` layers tall and moves up and down over time, so the
    // whole volume is covered without ever doing a huge scan in one frame.
    const int bandStart = mScanY;
    const int bandEnd = std::min(maxY, bandStart + ScanBandSize);

    std::vector<Entry> found;
    for (int y = bandStart; y < bandEnd; y++)
    {
        for (int dx = -radius; dx <= radius; dx++)
        {
            for (int dz = -radius; dz <= radius; dz++)
            {
                const glm::ivec3 pos(center.x + dx, y, center.z + dz);

                // Skip the corners of the square radius to keep the area round.
                if (dx * dx + dz * dz > radius * radius) continue;

                const Block* block = blockSource->getBlock(pos);
                if (!block || !block->mLegacy) continue;
                if (block->mLegacy->getBlockId() == 0) continue;

                std::string name = block->mLegacy->mName;
                std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
                    return static_cast<char>(std::tolower(c));
                });
                if (name.empty()) continue;

                const bool farm = isFarmBlock(name);
                // A farm block is only shown when the farm filter is on, a
                // storage block only when its own filter is on.
                if (farm)
                {
                    if (!mDetectFarmBlocks) continue;
                }
                else if (!isEnabledFor(name))
                {
                    continue;
                }

                Entry entry;
                entry.pos = pos;
                entry.name = std::move(name);
                entry.storageKind = farm ? 0 : static_cast<int>(storageKindFor(entry.name));
                entry.isFarmBlock = farm;
                entry.distance = glm::distance(glm::vec3(pos), playerPos);
                found.push_back(std::move(entry));
            }
        }
    }

    // Move the scan cursor to the next band, wrapping around when it reaches
    // the top of the world.
    mScanY = bandEnd;
    if (mScanY >= maxY)
    {
        mScanY = minY;
    }

    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        // The entries of the band we just scanned are replaced completely,
        // so blocks that were removed in the meantime disappear again. The
        // entries of the other bands are kept as they are.
        mEntries.erase(std::remove_if(mEntries.begin(), mEntries.end(),
                                      [&](const Entry& e) { return e.pos.y >= bandStart && e.pos.y < bandEnd; }),
                       mEntries.end());
        mEntries.insert(mEntries.end(), found.begin(), found.end());
    }
}

bool StorageDetector::isEnabledFor(const std::string& name) const
{
    using SK = DonutSMP::StorageKind;
    switch (storageKindFor(name))
    {
    case SK::Chest: return mDetectChests.mValue;
    case SK::TrappedChest: return mDetectTrappedChests.mValue;
    case SK::EnderChest: return mDetectEnderChests.mValue;
    case SK::Barrel: return mDetectBarrels.mValue;
    case SK::ShulkerBox: return mDetectShulkerBoxes.mValue;
    case SK::Bookshelf: return mDetectBookshelves.mValue;
    case SK::Hopper: return mDetectHoppers.mValue;
    case SK::Dispenser: return mDetectDispensers.mValue;
    case SK::Dropper: return mDetectDroppers.mValue;
    case SK::Furnace: return mDetectFurnaces.mValue;
    case SK::Other:
    default: return mDetectOtherContainers.mValue;
    }
}

DonutSMP::StorageKind StorageDetector::storageKindFor(const std::string& name) const
{
    return DonutSMP::classifyStorage(name);
}

bool StorageDetector::isFarmBlock(const std::string& name) const
{
    // The farm mechanism blocks are the ones that move items around. They are
    // a separate filter from the storage blocks because a lot of them are
    // part of a farm rather than a storage room.
    return name == "piston" || name == "sticky_piston" ||
           name == "observer" || name == "redstone_torch" ||
           name == "redstone_wire" || name == "redstone_block" ||
           name == "repeater" || name == "comparator" || name == "lever" ||
           name == "target" || name == "note_block";
}

ImColor StorageDetector::colorFor(const Entry& entry) const
{
    if (entry.isFarmBlock) return mColorFarm.getAsImColor();

    using SK = DonutSMP::StorageKind;
    switch (static_cast<SK>(entry.storageKind))
    {
    case SK::Chest: return mColorChest.getAsImColor();
    case SK::TrappedChest: return mColorTrappedChest.getAsImColor();
    case SK::EnderChest: return mColorEnderChest.getAsImColor();
    case SK::Barrel: return mColorBarrel.getAsImColor();
    case SK::ShulkerBox: return mColorShulkerBox.getAsImColor();
    case SK::Bookshelf: return mColorBookshelf.getAsImColor();
    case SK::Hopper: return mColorHopper.getAsImColor();
    case SK::Dispenser: return mColorDispenser.getAsImColor();
    case SK::Dropper: return mColorDropper.getAsImColor();
    case SK::Furnace: return mColorFurnace.getAsImColor();
    case SK::Other:
    default: return mColorOther.getAsImColor();
    }
}

void StorageDetector::onRenderEvent(RenderEvent& event)
{
    if (!mRenderBoxes && !mRenderFilled && !mShowName) return;

    ClientInstance* ci = ClientInstance::get();
    if (!ci) return;
    BlockSource* blockSource = ci->getBlockSource();
    if (!blockSource) return;
    Actor* player = ci->getLocalPlayer();
    if (!player) return;

    renderEntries();
}

void StorageDetector::renderEntries()
{
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    const float thickness = mOutlineThickness.as<float>();
    const float opacity = mOpacity.as<float>();

    std::vector<Entry> snapshot;
    {
        std::lock_guard<std::mutex> lock(mEntryMutex);
        snapshot = mEntries;
    }

    for (const auto& entry : snapshot)
    {
        // The block occupies the whole cube at that position.
        const glm::vec3 minPos(entry.pos.x, entry.pos.y, entry.pos.z);
        const glm::vec3 maxPos(entry.pos.x + 1.f, entry.pos.y + 1.f, entry.pos.z + 1.f);

        ImVec2 screenMin;
        ImVec2 screenMax;
        if (!RenderUtils::worldToScreen(minPos, screenMin)) continue;
        if (!RenderUtils::worldToScreen(maxPos, screenMax)) continue;

        ImColor color = colorFor(entry);
        color.Value.w = opacity;

        if (mRenderFilled)
        {
            drawList->AddRectFilled(screenMin, screenMax, color);
        }

        if (mRenderBoxes)
        {
            drawList->AddRect(screenMin, screenMax, color, 0.f, 0, thickness);
        }

        if (!mShowName) continue;

        // Build the label.
        std::string label;
        if (entry.isFarmBlock)
        {
            label = DonutSMP::prettifyBlockName(entry.name);
        }
        else
        {
            label = DonutSMP::storageKindName(static_cast<DonutSMP::StorageKind>(entry.storageKind));
        }

        if (mShowCoordinates)
        {
            label += "\n" + std::to_string(entry.pos.x) + ", " + std::to_string(entry.pos.y) + ", " + std::to_string(entry.pos.z);
        }
        if (mShowDistance)
        {
            label += "\n" + std::to_string(static_cast<int>(entry.distance)) + "m";
        }

        // Draw the label centred above the block.
        FontHelper::pushPrefFont(true, false, true);
        ImFont* font = ImGui::GetFont();
        const ImVec2 textSize = font->CalcTextSizeA(20.f, FLT_MAX, -1, label.c_str());
        const float centerX = (screenMin.x + screenMax.x) * 0.5f;
        const float topY = std::min(screenMin.y, screenMax.y);

        const ImVec2 textPos(centerX - textSize.x * 0.5f, topY - textSize.y - 4.f);

        // A small dark plate behind the text so it stays readable.
        drawList->AddRectFilled(
            ImVec2(textPos.x - 3.f, textPos.y - 2.f),
            ImVec2(textPos.x + textSize.x + 3.f, textPos.y + textSize.y + 2.f),
            IM_COL32(0, 0, 0, 110), 3.f);
        drawList->AddText(font, 20.f, textPos, color, label.c_str());
        ImGui::PopFont();
    }
}
