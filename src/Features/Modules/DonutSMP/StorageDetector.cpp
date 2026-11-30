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
                // The category decides which colour the block gets and which
                // group it is counted under.
                const auto category = DonutSMP::classifyBlockName(name);

                // A farm block is only shown when the farm filter is on, a
                // storage block only when its own filter is on. The newer
                // categories have a filter of their own.
                if (farm)
                {
                    if (!mDetectFarmBlocks) continue;
                }
                else if (!isCategoryEnabled(category, name))
                {
                    continue;
                }

                Entry entry;
                entry.pos = pos;
                entry.name = std::move(name);
                entry.storageKind = farm ? 0 : static_cast<int>(storageKindFor(entry.name));
                entry.category = static_cast<int>(category);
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

bool StorageDetector::isCategoryEnabled(DonutSMP::BlockCategory category, const std::string& name) const
{
    switch (category)
    {
    case DonutSMP::BlockCategory::Storage:
        // The storage category is split up further, so the per type filters
        // are checked in isEnabledFor instead.
        return isEnabledFor(name);
    case DonutSMP::BlockCategory::Machine: return mDetectMachines.mValue;
    case DonutSMP::BlockCategory::Utility: return mDetectUtility.mValue;
    case DonutSMP::BlockCategory::Redstone: return mDetectRedstone.mValue;
    case DonutSMP::BlockCategory::Spawner: return mDetectSpawners.mValue;
    case DonutSMP::BlockCategory::Farm: return mDetectFarmBlocks.mValue;
    case DonutSMP::BlockCategory::Other: return mDetectOtherContainers.mValue;
    case DonutSMP::BlockCategory::None:
    default: return false;
    }
}

bool StorageDetector::isEnabledFor(const std::string& name) const
{
    using SK = DonutSMP::StorageKind;

    // The category is checked first. A block that belongs to one of the
    // newer categories (machine, utility, redstone, spawner) is decided by
    // that category and not by the old storage kinds.
    const auto category = DonutSMP::classifyBlockName(name);
    switch (category)
    {
    case DonutSMP::BlockCategory::Machine:
    case DonutSMP::BlockCategory::Utility:
    case DonutSMP::BlockCategory::Redstone:
    case DonutSMP::BlockCategory::Spawner:
    case DonutSMP::BlockCategory::Farm:
        return isCategoryEnabled(category, name);
    case DonutSMP::BlockCategory::Storage:
    case DonutSMP::BlockCategory::Other:
    case DonutSMP::BlockCategory::None:
    default:
        break;
    }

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

    // The newer categories have their own colour.
    switch (static_cast<DonutSMP::BlockCategory>(entry.category))
    {
    case DonutSMP::BlockCategory::Machine: return mColorMachine.getAsImColor();
    case DonutSMP::BlockCategory::Utility: return mColorUtility.getAsImColor();
    case DonutSMP::BlockCategory::Redstone: return mColorRedstone.getAsImColor();
    case DonutSMP::BlockCategory::Spawner: return mColorSpawner.getAsImColor();
    case DonutSMP::BlockCategory::Farm: return mColorFarm.getAsImColor();
    default:
        break;
    }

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

std::vector<StorageDetector::MergeGroup> StorageDetector::buildMergeGroups(const std::vector<Entry>& entries) const
{
    std::vector<MergeGroup> groups;

    const float mergeDistance = mMergeNearby.as<float>();
    if (mergeDistance <= 0.f)
    {
        // Merging is off, every block gets its own box.
        for (const auto& entry : entries)
        {
            MergeGroup group;
            group.min = entry.pos;
            group.max = entry.pos;
            group.count = 1;
            group.color = colorFor(entry);
            groups.push_back(group);
        }
        return groups;
    }

    // Blocks that are close to each other are put into the same group, so a
    // row of chests becomes a single long box instead of a row of boxes.
    // The groups are built in the order the entries come in, so the result
    // is stable between frames.
    for (const auto& entry : entries)
    {
        bool merged = false;
        for (auto& group : groups)
        {
            // The group grows by one block in every direction, so a block
            // that touches the group is part of it.
            const glm::ivec3 pad(1);
            const glm::ivec3 groupMax = group.max + pad;

            const bool closeX = entry.pos.x >= group.min.x - mergeDistance && entry.pos.x <= groupMax.x + mergeDistance;
            const bool closeY = entry.pos.y >= group.min.y - mergeDistance && entry.pos.y <= groupMax.y + mergeDistance;
            const bool closeZ = entry.pos.z >= group.min.z - mergeDistance && entry.pos.z <= groupMax.z + mergeDistance;

            if (!closeX || !closeY || !closeZ) continue;

            group.min = glm::min(group.min, entry.pos);
            group.max = glm::max(group.max, entry.pos);
            group.count++;
            merged = true;
            break;
        }

        if (!merged)
        {
            MergeGroup group;
            group.min = entry.pos;
            group.max = entry.pos;
            group.count = 1;
            group.color = colorFor(entry);
            groups.push_back(group);
        }
    }

    return groups;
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

    if (snapshot.empty()) return;

    // The blocks that are closest are the ones that matter, so they are put
    // first. That way a limit on the number of labels keeps the useful ones
    // instead of an arbitrary set.
    if (mSortByDistance.mValue)
    {
        std::stable_sort(snapshot.begin(), snapshot.end(),
                         [](const Entry& a, const Entry& b) { return a.distance < b.distance; });
    }

    // --- The boxes ---------------------------------------------------------
    if (mRenderBoxes || mRenderFilled)
    {
        const auto groups = buildMergeGroups(snapshot);
        for (const auto& group : groups)
        {
            const glm::vec3 minPos(group.min.x, group.min.y, group.min.z);
            const glm::vec3 maxPos(group.max.x + 1.f, group.max.y + 1.f, group.max.z + 1.f);

            ImVec2 screenMin;
            ImVec2 screenMax;
            if (!RenderUtils::worldToScreen(minPos, screenMin)) continue;
            if (!RenderUtils::worldToScreen(maxPos, screenMax)) continue;

            ImColor color = group.color;
            color.Value.w = opacity;

            if (mRenderFilled)
            {
                drawList->AddRectFilled(screenMin, screenMax, color);
            }

            if (mRenderBoxes)
            {
                drawList->AddRect(screenMin, screenMax, color, 0.f, 0, thickness);
            }
        }
    }

    if (!mShowName) return;

    // --- The labels --------------------------------------------------------
    // A label for every single block turns the screen into a wall of text,
    // which is both hard to read and very obvious to other players. Only a
    // limited number of the closest blocks get a label.
    const int maxLabels = static_cast<int>(mMaxLabels.as<int>());
    const float labelDistance = mLabelDistance.as<float>();

    int labelsDrawn = 0;
    for (const auto& entry : snapshot)
    {
        if (maxLabels > 0 && labelsDrawn >= maxLabels) break;
        if (mHideFarLabels && entry.distance > labelDistance) continue;

        const glm::vec3 minPos(entry.pos.x, entry.pos.y, entry.pos.z);
        const glm::vec3 maxPos(entry.pos.x + 1.f, entry.pos.y + 1.f, entry.pos.z + 1.f);

        ImVec2 screenMin;
        ImVec2 screenMax;
        if (!RenderUtils::worldToScreen(minPos, screenMin)) continue;
        if (!RenderUtils::worldToScreen(maxPos, screenMax)) continue;

        ImColor color = colorFor(entry);
        color.Value.w = opacity;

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

        // The name and the distance are on one line, the coordinates only
        // when they are asked for. A three line label is a lot of screen.
        if (mShowDistance)
        {
            label += " " + std::to_string(static_cast<int>(entry.distance)) + "m";
        }
        if (mShowCoordinates)
        {
            label += "\n" + std::to_string(entry.pos.x) + ", " + std::to_string(entry.pos.y) + ", " + std::to_string(entry.pos.z);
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

        labelsDrawn++;
    }
}
