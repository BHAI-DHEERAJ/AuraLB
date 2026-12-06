#include "StorageESP.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>

#include <algorithm>
#include <cmath>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    // Horion colours by container type; the same palette is used here.
    ImU32 containerColor(StorageESP::Category category, const std::string& name)
    {
        switch (category)
        {
        case StorageESP::Category::EnderChest: return IM_COL32(160, 90, 255, 255);
        case StorageESP::Category::Shulker: return IM_COL32(255, 130, 200, 255);
        case StorageESP::Category::Furnace: return IM_COL32(180, 180, 190, 255);
        case StorageESP::Category::Spawner: return IM_COL32(90, 200, 120, 255);
        case StorageESP::Category::Chest:
            if (name.find("barrel") != std::string::npos) return IM_COL32(226, 176, 110, 255);
            if (name.find("trapped") != std::string::npos) return IM_COL32(255, 106, 122, 255);
            if (name.find("hopper") != std::string::npos) return IM_COL32(120, 120, 130, 255);
            return IM_COL32(255, 206, 106, 255);
        default: return IM_COL32(255, 255, 255, 255);
        }
    }
}

void StorageESP::onEnable()
{
    mContainers.clear();
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &StorageESP::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &StorageESP::onRender>(this);
}

void StorageESP::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &StorageESP::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &StorageESP::onRender>(this);
    mContainers.clear();
}

bool StorageESP::wants(const std::string& name, Category& out) const
{
    if (name.find("ender_chest") != std::string::npos)
    {
        out = Category::EnderChest;
        return mEnderChests.mValue;
    }
    if (name.find("shulker") != std::string::npos)
    {
        out = Category::Shulker;
        return mShulkers.mValue;
    }
    if (name.find("spawner") != std::string::npos)
    {
        out = Category::Spawner;
        return mSpawners.mValue;
    }
    if (name.find("furnace") != std::string::npos || name.find("smoker") != std::string::npos)
    {
        out = Category::Furnace;
        return mFurnaces.mValue;
    }
    if (name.find("chest") != std::string::npos || name.find("barrel") != std::string::npos ||
        name.find("hopper") != std::string::npos || name.find("dropper") != std::string::npos ||
        name.find("dispenser") != std::string::npos)
    {
        out = Category::Chest;
        return mChests.mValue;
    }
    out = Category::Other;
    return false;
}

void StorageESP::scan()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    mContainers.clear();

    // Containers are single blocks, so the scan walks chunks and only checks the
    // y layers a container can sit in. That is what makes a 9999 block radius
    // usable: a full cube at that range is 8 * 10^12 block reads.
    const glm::vec3 myPos = *player->getPos();
    const int centreX = static_cast<int>(std::floor(myPos.x / 16.f));
    const int centreZ = static_cast<int>(std::floor(myPos.z / 16.f));
    const int chunkRange = std::min(64, static_cast<int>(mRadius.mValue / 16.f) + 1);

    const int buildHeight = blockSource->getBuildHeight();
    const int buildDepth = blockSource->getBuildDepth();
    const int top = std::min(320, buildHeight);
    const int bottom = std::max(-64, buildHeight - buildDepth);

    for (int dx = -chunkRange; dx <= chunkRange; ++dx)
        for (int dz = -chunkRange; dz <= chunkRange; ++dz)
        {
            if (std::sqrt(static_cast<float>(dx * dx + dz * dz)) * 16.f > mRadius.mValue + 16.f) continue;
            // reading an unloaded chunk returns garbage, skip it entirely
            if (!blockSource->isChunkLoaded(ChunkPos(centreX + dx, centreZ + dz))) continue;

            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z)
                {
                    const int worldX = (centreX + dx) * 16 + x;
                    const int worldZ = (centreZ + dz) * 16 + z;

                    for (int y = bottom; y < top; ++y)
                    {
                        Block* block = blockSource->getBlock(glm::ivec3(worldX, y, worldZ));
                        if (!block) continue;
                        auto* legacy = block->toLegacy();
                        if (!legacy || legacy->isAir()) continue;

                        const std::string& name = legacy->mName;
                        if (name.empty()) continue;

                        Category category{};
                        if (!wants(name, category)) continue;

                        mContainers.push_back({glm::ivec3(worldX, y, worldZ), name, category});
                        if (mContainers.size() > 4096) return;
                    }
                }
        }
}

void StorageESP::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    if (NOW - mLastScan < 1500) return;
    mLastScan = NOW;
    scan();
}

void StorageESP::onRender(RenderEvent& event)
{
    if (mContainers.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 origin(screen.x * 0.5f, screen.y);

    for (const auto& container : mContainers)
    {
        const glm::vec3 min = glm::vec3(container.mPos) + glm::vec3(0.05f);
        const glm::vec3 max = glm::vec3(container.mPos) + glm::vec3(0.95f);

        ImVec2 pts[8]{};
        const glm::vec3 corners[8] = {{min.x, min.y, min.z}, {max.x, min.y, min.z}, {max.x, min.y, max.z},
                                      {min.x, min.y, max.z}, {min.x, max.y, min.z}, {max.x, max.y, min.z},
                                      {max.x, max.y, max.z}, {min.x, max.y, max.z}};

        bool visible = false;
        for (int i = 0; i < 8; ++i)
            visible |= RenderUtils::worldToScreen(corners[i], pts[i]);
        if (!visible) continue;

        ImU32 col = containerColor(container.mCategory, container.mName);

        if (mDistanceFade.mValue)
        {
            // Horion fades the box with eye distance so far away containers do
            // not clutter the screen
            const glm::vec3 eye = *ClientInstance::get()->getLocalPlayer()->getPos();
            const float distance = glm::distance(eye, glm::vec3(container.mPos));
            const float fade = std::clamp(1.f - distance / std::max(32.f, mRadius.mValue), 0.15f, 1.f);
            col = (col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(fade * 255.f) << IM_COL32_A_SHIFT);
        }

        if (mFill.mValue)
        {
            // top and bottom face
            dl->AddConvexPolyFilled(pts, 4, ImU32(col & ~IM_COL32_A_MASK) | (60u << IM_COL32_A_SHIFT));
            dl->AddConvexPolyFilled(&pts[4], 4, ImU32(col & ~IM_COL32_A_MASK) | (60u << IM_COL32_A_SHIFT));
        }

        static const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                         {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
        for (const auto& edge : edges) dl->AddLine(pts[edge[0]], pts[edge[1]], col, 1.4f);

        if (mTracers.mValue)
        {
            const glm::vec3 center = glm::vec3(container.mPos) + glm::vec3(0.5f);
            ImVec2 centerScreen{};
            if (RenderUtils::worldToScreen(center, centerScreen))
                dl->AddLine(origin, centerScreen, ImU32(col & ~IM_COL32_A_MASK) | (150u << IM_COL32_A_SHIFT), 1.2f);
        }
    }
}
