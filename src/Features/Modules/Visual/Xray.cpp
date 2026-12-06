#include "Xray.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/Options.hpp>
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
    mOriginalGamma = -1.f;

    // Highlighting ores is pointless in the dark, so the world is brightened
    // while xray is on (the same trick FullBright uses).
    if (mFullBright.mValue)
    {
        if (auto* ci = ClientInstance::get())
        {
            if (auto* options = ci->getOptions())
            {
                if (options->mGfxGamma)
                {
                    mOriginalGamma = options->mGfxGamma->mValue;
                    options->mGfxGamma->mValue = 12.f;
                }
            }
        }
    }
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &Xray::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &Xray::onRender>(this);
}

void Xray::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &Xray::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Xray::onRender>(this);
    mBlocks.clear();

    if (mOriginalGamma >= 0.f)
    {
        if (auto* ci = ClientInstance::get())
            if (auto* options = ci->getOptions())
                if (options->mGfxGamma) options->mGfxGamma->mValue = mOriginalGamma;
        mOriginalGamma = -1.f;
    }
}

void Xray::scan()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    mBlocks.clear();

    // Walked chunk by chunk: the cube version of this at a 9999 radius is
    // 8 * 10^12 reads, a chunk walk is around 15 million and finds the same ores
    // that are actually visible in the loaded world.
    const glm::vec3 myPos = *player->getPos();
    const int centreX = static_cast<int>(std::floor(myPos.x / 16.f));
    const int centreZ = static_cast<int>(std::floor(myPos.z / 16.f));
    const int chunkRange = std::min(64, static_cast<int>(mRange.mValue / 16.f) + 1);

    const int buildHeight = blockSource->getBuildHeight();
    const int buildDepth = blockSource->getBuildDepth();
    const int top = std::min(320, buildHeight);
    const int bottom = std::max(-64, buildHeight - buildDepth);

    for (int dx = -chunkRange; dx <= chunkRange; ++dx)
        for (int dz = -chunkRange; dz <= chunkRange; ++dz)
        {
            if (std::sqrt(static_cast<float>(dx * dx + dz * dz)) * 16.f > mRange.mValue + 16.f) continue;
            // reading an unloaded chunk returns garbage, skip it entirely
            if (!blockSource->isChunkLoaded(ChunkPos(centreX + dx, centreZ + dz))) continue;

            for (int x = 0; x < 16; ++x)
                for (int z = 0; z < 16; ++z)
                {
                    const int worldX = (centreX + dx) * 16 + x;
                    const int worldZ = (centreZ + dz) * 16 + z;

                    for (int y = bottom; y < top; ++y)
                    {
                        const glm::ivec3 pos(worldX, y, worldZ);
                        Block* block = blockSource->getBlock(pos);
                        if (!block || !block->toLegacy() || block->toLegacy()->isAir()) continue;

                        const std::string& name = block->toLegacy()->mName;
                        if (name.empty()) continue;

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
                        if (mBlocks.size() > 8192) return;
                    }
                }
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

    const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                              {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

    for (const auto& ore : mBlocks)
    {
        const glm::vec3 base(ore.mPos);

        if (mTracers.mValue)
        {
            ImVec2 centre{};
            if (RenderUtils::worldToScreen(base + glm::vec3(0.5f), centre))
                dl->AddLine(origin, centre, ImColor(ore.mColor), 1.4f);
        }

        if (!mBoxes.mValue)
        {
            ImVec2 screenPos{};
            if (!RenderUtils::worldToScreen(base + glm::vec3(0.5f), screenPos)) continue;
            const float box = 4.f;
            dl->AddRectFilled(ImVec2(screenPos.x - box, screenPos.y - box), ImVec2(screenPos.x + box, screenPos.y + box),
                              ore.mColor, 1.5f);
            continue;
        }

        const glm::vec3 corners[8] = {base,                         base + glm::vec3(1, 0, 0),
                                      base + glm::vec3(1, 0, 1),     base + glm::vec3(0, 0, 1),
                                      base + glm::vec3(0, 1, 0),     base + glm::vec3(1, 1, 0),
                                      base + glm::vec3(1, 1, 1),     base + glm::vec3(0, 1, 1)};

        ImVec2 projected[8];
        bool valid[8];
        for (int i = 0; i < 8; ++i) valid[i] = RenderUtils::worldToScreen(corners[i], projected[i]);

        for (const auto& edge : edges)
        {
            if (!valid[edge[0]] || !valid[edge[1]]) continue;
            dl->AddLine(projected[edge[0]], projected[edge[1]], ore.mColor, 1.6f);
        }
    }
}
