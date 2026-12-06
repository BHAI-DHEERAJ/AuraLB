#include "RespawnAnchorESP.hpp"

#include <cmath>
#include <cstdio>

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

//
// A respawn anchor is a full block, so one block per (x, z) column can match and
// it only lives in a couple of y layers. Walking every loaded chunk in range
// vertically costs nothing compared to a full cube scan, which is what makes a
// 9999 block range usable here.
//
void RespawnAnchorESP::onEnable()
{
    mAnchors.clear();
    mLastScan = 0;
    mChunkCursor = 0;
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &RespawnAnchorESP::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &RespawnAnchorESP::onRender>(this);
}

void RespawnAnchorESP::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &RespawnAnchorESP::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &RespawnAnchorESP::onRender>(this);
    mAnchors.clear();
}

void RespawnAnchorESP::scanChunk(int chunkX, int chunkZ)
{
    // nothing to do when the result budget is already full
    if (mAnchors.size() >= static_cast<size_t>(mMaxResults.mValue)) return;

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    const glm::vec3 myPos = *player->getPos();
    const int buildHeight = blockSource->getBuildHeight();
    const int buildDepth = blockSource->getBuildDepth();

    const int top = std::min(320, buildHeight);
    const int bottom = std::max(-64, buildHeight - buildDepth);

    for (int x = 0; x < 16; ++x)
    {
        for (int z = 0; z < 16; ++z)
        {
            const int worldX = chunkX * 16 + x;
            const int worldZ = chunkZ * 16 + z;

            // only a column scan is needed: the anchor occupies a single block
            for (int y = bottom; y < top; ++y)
            {
                Block* block = blockSource->getBlock(glm::ivec3(worldX, y, worldZ));
                if (!block) continue;
                auto* legacy = block->toLegacy();
                if (!legacy || legacy->isAir()) continue;

                std::string name = legacy->mName;
                if (name.empty()) continue;

                const bool anchor = name.find("respawn_anchor") != std::string::npos;
                const bool bed = mBeds.mValue && name.find("bed") != std::string::npos;
                if (!anchor && !bed) continue;

                const glm::vec3 pos = glm::vec3(worldX + 0.5f, y + 0.5f, worldZ + 0.5f);
                const float distance = glm::length(pos - myPos);
                if (distance > mRange.mValue) continue;

                if (mAnchors.size() >= static_cast<size_t>(mMaxResults.mValue)) return;
                mAnchors.push_back({glm::ivec3(worldX, y, worldZ), name, distance});
            }
        }
    }
}

void RespawnAnchorESP::scan()
{
    if (mAnchors.size() >= static_cast<size_t>(mMaxResults.mValue)) return;

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    mAnchors.clear();

    // every loaded chunk inside the range, walked in rings around the player
    const glm::vec3 myPos = *player->getPos();
    const int centreX = static_cast<int>(std::floor(myPos.x / 16.f));
    const int centreZ = static_cast<int>(std::floor(myPos.z / 16.f));
    const int chunkRange = std::min(64, static_cast<int>(mRange.mValue / 16.f) + 1);

    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!blockSource) return;

    for (int dx = -chunkRange; dx <= chunkRange; ++dx)
        for (int dz = -chunkRange; dz <= chunkRange; ++dz)
        {
            if (static_cast<float>(std::sqrt(static_cast<float>(dx * dx + dz * dz)) * 16.f) > mRange.mValue + 16.f) continue;
            if (!blockSource->isChunkLoaded(ChunkPos(centreX + dx, centreZ + dz))) continue;
            scanChunk(centreX + dx, centreZ + dz);
            if (mAnchors.size() >= static_cast<size_t>(mMaxResults.mValue)) return;
        }
}

void RespawnAnchorESP::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    // a full sweep is heavy, twice a second is plenty for a static block
    if (NOW - mLastScan < 500) return;
    mLastScan = NOW;
    scan();
}

void RespawnAnchorESP::onRender(RenderEvent& event)
{
    if (mAnchors.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const ImColor accent = ColorUtils::getThemedColor(0);
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 centre(screen.x * 0.5f, screen.y);

    for (const auto& anchor : mAnchors)
    {
        const glm::vec3 pos(anchor.mPos);
        ImVec2 screenPos{};
        const bool visible = RenderUtils::worldToScreen(pos + glm::vec3(0.5f, 0.5f, 0.5f), screenPos);

        if (mMode.mValue != RenderMode::Box && visible)
            dl->AddLine(centre, screenPos, ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.7f), 1.5f);

        if (mMode.mValue == RenderMode::Tracer) continue;

        // the box is drawn in world space and projected, so it stays correct
        glm::vec3 corners[8] = {
            pos + glm::vec3(0.f, 0.f, 0.f), pos + glm::vec3(1.f, 0.f, 0.f), pos + glm::vec3(1.f, 0.f, 1.f),
            pos + glm::vec3(0.f, 0.f, 1.f), pos + glm::vec3(0.f, 1.f, 0.f), pos + glm::vec3(1.f, 1.f, 0.f),
            pos + glm::vec3(1.f, 1.f, 1.f), pos + glm::vec3(0.f, 1.f, 1.f)};

        const int edges[12][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6},
                                  {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};

        ImVec2 projected[8];
        bool valid[8];
        for (int i = 0; i < 8; ++i) valid[i] = RenderUtils::worldToScreen(corners[i], projected[i]);

        const ImU32 colour = mFill.mValue
                                 ? ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.35f)
                                 : ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.9f);

        for (const auto& edge : edges)
        {
            if (!valid[edge[0]] || !valid[edge[1]]) continue;
            dl->AddLine(projected[edge[0]], projected[edge[1]], colour, 1.4f);
        }

        if (mFill.mValue)
        {
            const ImU32 fill = ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.16f);
            const int faces[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
            for (const auto& face : faces)
            {
                bool ok = true;
                for (int i = 0; i < 4; ++i) ok = ok && valid[face[i]];
                if (!ok) continue;
                dl->AddQuadFilled(projected[face[0]], projected[face[1]], projected[face[2]], projected[face[3]], fill);
            }
        }

        if (mShowDistance.mValue && visible)
        {
            char text[32];
            snprintf(text, sizeof(text), "%.0fm", anchor.mDistance);
            dl->AddText(ImVec2(screenPos.x + 4.f, screenPos.y - 10.f),
                        ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.9f), text);
        }
    }
}
