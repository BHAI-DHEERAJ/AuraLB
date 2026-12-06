#include "StorageESP.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    ImU32 containerColor(const std::string& name)
    {
        if (name.find("ender_chest") != std::string::npos) return IM_COL32(160, 90, 255, 255);
        if (name.find("shulker") != std::string::npos) return IM_COL32(255, 130, 200, 255);
        if (name.find("barrel") != std::string::npos) return IM_COL32(226, 176, 110, 255);
        if (name.find("trapped") != std::string::npos) return IM_COL32(255, 106, 122, 255);
        return IM_COL32(255, 206, 106, 255);
    }

    bool isContainer(const std::string& name)
    {
        return name.find("chest") != std::string::npos || name.find("barrel") != std::string::npos ||
               name.find("shulker") != std::string::npos;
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

void StorageESP::scan()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    mContainers.clear();
    const glm::ivec3 origin = *player->getPos();
    const int radius = static_cast<int>(mRadius.mValue);

    for (int x = -radius; x <= radius; ++x)
        for (int y = -radius; y <= radius; ++y)
            for (int z = -radius; z <= radius; ++z)
            {
                const glm::ivec3 pos = origin + glm::ivec3(x, y, z);
                Block* block = blockSource->getBlock(pos);
                if (!block || !block->toLegacy() || block->toLegacy()->isAir()) continue;

                const std::string name = block->toLegacy()->mName;
                if (!isContainer(name)) continue;

                mContainers.push_back({pos, name});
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

        const ImU32 col = containerColor(container.mName);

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
