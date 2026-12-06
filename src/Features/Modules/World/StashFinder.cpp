#include "StashFinder.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/BaseTickEvent.hpp>
#include <Features/Events/RenderEvent.hpp>

#include <cmath>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Block.hpp>
#include <SDK/Minecraft/World/BlockLegacy.hpp>
#include <SDK/Minecraft/World/BlockSource.hpp>
#include <Utils/GameUtils/ChatUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void StashFinder::onEnable()
{
    mFound.clear();
    mNotified.clear();
    gFeatureManager->mDispatcher->listen<BaseTickEvent, &StashFinder::onBaseTick>(this);
    gFeatureManager->mDispatcher->listen<RenderEvent, &StashFinder::onRender>(this);
}

void StashFinder::onDisable()
{
    gFeatureManager->mDispatcher->deafen<BaseTickEvent, &StashFinder::onBaseTick>(this);
    gFeatureManager->mDispatcher->deafen<RenderEvent, &StashFinder::onRender>(this);
    mFound.clear();
}

bool StashFinder::matches(const std::string& name) const
{
    static const char* chests[] = {"chest", "barrel", "shulker_box", "ender_chest", "trapped_chest"};
    static const char* ores[] = {"diamond_ore", "deepslate_diamond_ore", "emerald_ore", "deepslate_emerald_ore",
                                 "gold_ore", "deepslate_gold_ore", "iron_ore", "deepslate_iron_ore",
                                 "ancient_debris", "nether_gold_ore", "lapis_ore", "deepslate_lapis_ore"};
    static const char* spawners[] = {"spawner"};

    auto contains = [&](const char* const* list, size_t count) {
        for (size_t i = 0; i < count; ++i)
            if (name.find(list[i]) != std::string::npos) return true;
        return false;
    };

    switch (mTarget.mValue)
    {
    case Target::Chests: return contains(chests, std::size(chests));
    case Target::Ores: return contains(ores, std::size(ores));
    case Target::Spawners: return contains(spawners, std::size(spawners));
    case Target::All:
        return contains(chests, std::size(chests)) || contains(ores, std::size(ores)) ||
               contains(spawners, std::size(spawners));
    }
    return false;
}

void StashFinder::scan()
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    auto* blockSource = ci ? ci->getBlockSource() : nullptr;
    if (!player || !blockSource) return;

    mFound.clear();

    // Walked chunk by chunk instead of as a cube around the player: at a 9999
    // block radius a cube is 8 * 10^12 reads, a chunk walk is around 15 million.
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
                        const glm::ivec3 pos(worldX, y, worldZ);
                        Block* block = blockSource->getBlock(pos);
                        if (!block || !block->toLegacy()) continue;
                        if (block->toLegacy()->isAir()) continue;

                        const std::string& name = block->toLegacy()->mName;
                        if (name.empty() || !matches(name)) continue;

                        mFound.push_back({pos, name});

                        const std::string key = std::to_string(pos.x) + "," + std::to_string(pos.y) + "," + std::to_string(pos.z);
                        if (mNotify.mValue && !mNotified.contains(key))
                        {
                            mNotified[key] = NOW;
                            ChatUtils::displayClientMessage("§7Found §f" + name + " §7at §f" + std::to_string(pos.x) + " " +
                                                            std::to_string(pos.y) + " " + std::to_string(pos.z));
                        }

                        if (mFound.size() > 2048) return;
                    }
                }
        }
}

void StashFinder::onBaseTick(BaseTickEvent& event)
{
    if (!event.mActor) return;
    // the scan is expensive, two seconds between scans is plenty
    if (NOW - mLastScan < 2000) return;
    mLastScan = NOW;
    scan();
}

void StashFinder::onRender(RenderEvent& event)
{
    if (mFound.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    const ImColor accent = ColorUtils::getThemedColor(0);
    const ImVec2 screen = ImGui::GetIO().DisplaySize;

    for (const auto& found : mFound)
    {
        const glm::vec3 center = glm::vec3(found.mPos) + glm::vec3(0.5f, 0.5f, 0.5f);
        ImVec2 pos{};
        if (!RenderUtils::worldToScreen(center, pos)) continue;

        const float dx = pos.x - screen.x * 0.5f;
        const float dy = pos.y - screen.y * 0.5f;
        const float distance = std::sqrt(dx * dx + dy * dy);

        if (mTracers.mValue && distance > 12.f)
        {
            dl->AddLine(ImVec2(screen.x * 0.5f, screen.y), pos, ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.65f), 1.4f);
        }
        dl->AddRectFilled(ImVec2(pos.x - 2.5f, pos.y - 2.5f), ImVec2(pos.x + 2.5f, pos.y + 2.5f), accent, 1.f);
    }
}
