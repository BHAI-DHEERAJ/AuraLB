#include "Xray.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

namespace
{
    ImU32 oreColor(const std::string& name, bool& matched)
    {
        matched = true;
        if (name.find("diamond") != std::string::npos) return IM_COL32(96, 226, 230, 255);
        if (name.find("emerald") != std::string::npos) return IM_COL32(64, 226, 122, 255);
        if (name.find("gold") != std::string::npos) return IM_COL32(255, 206, 74, 255);
        if (name.find("iron") != std::string::npos) return IM_COL32(226, 200, 176, 255);
        if (name.find("redstone") != std::string::npos) return IM_COL32(255, 78, 78, 255);
        if (name.find("lapis") != std::string::npos) return IM_COL32(78, 122, 255, 255);
        if (name.find("copper") != std::string::npos) return IM_COL32(240, 140, 90, 255);
        if (name.find("coal") != std::string::npos) return IM_COL32(150, 150, 150, 255);
        if (name.find("quartz") != std::string::npos) return IM_COL32(240, 234, 226, 255);

        matched = false;
        return IM_COL32_WHITE;
    }
}

void Xray::onEnable()
{
    mBlocks.clear();
    mLastScan = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Xray::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &Xray::onRender>(this);
}

void Xray::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Xray::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Xray::onRender>(this);
    mBlocks.clear();
}

void Xray::scan()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    mBlocks.clear();

    const glm::ivec3 origin = *player->getPos();
    const int radius = static_cast<int>(mRange.mValue);

    for (int x = -radius; x <= radius; ++x)
        for (int y = -radius; y <= radius; ++y)
            for (int z = -radius; z <= radius; ++z)
            {
                const glm::ivec3 pos = origin + glm::ivec3(x, y, z);
                Block* block = blockSource->getBlock(pos);
                if (!block || !block->toLegacy() || block->toLegacy()->isAir()) continue;

                const std::string name = block->toLegacy()->mName;

                if (mContainers.mValue && (name.find("chest") != std::string::npos || name.find("barrel") != std::string::npos))
                {
                    mBlocks.push_back({pos, IM_COL32(255, 206, 106, 255)});
                    continue;
                }

                if (mDebris.mValue && name.find("ancient_debris") != std::string::npos)
                {
                    mBlocks.push_back({pos, IM_COL32(160, 110, 90, 255)});
                    continue;
                }

                if (!mOres.mValue || name.find("ore") == std::string::npos) continue;

                bool matched = false;
                const ImU32 color = oreColor(name, matched);
                if (!matched) continue;

                mBlocks.push_back({pos, color});
            }
}

void Xray::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    if (NOW - mLastScan < 1200) return;
    mLastScan = NOW;
    scan();
}

void Xray::onRender(RenderEvent& event)
{
    if (mBlocks.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 origin(screen.x * 0.5f, screen.y);

    for (const auto& ore : mBlocks)
    {
        const glm::vec3 center = glm::vec3(ore.mPos) + glm::vec3(0.5f);

        ImVec2 screenPos{};
        if (!RenderUtils::worldToScreen(center, screenPos)) continue;

        const float box = 4.f;
        dl->AddRectFilled(ImVec2(screenPos.x - box, screenPos.y - box), ImVec2(screenPos.x + box, screenPos.y + box),
                          ore.mColor, 1.5f);

        if (mTracers.mValue) dl->AddLine(origin, screenPos, ore.mColor, 1.f);
    }
}
