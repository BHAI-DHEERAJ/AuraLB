#include "ExtendedBlockReach.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void ExtendedBlockReach::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &ExtendedBlockReach::onRender>(this);
}

void ExtendedBlockReach::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &ExtendedBlockReach::onRender>(this);
}

void ExtendedBlockReach::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const glm::vec3 pos = *player->getPos();
    const float range = mRange.mValue;
    const ImU32 color = ColorUtils::getThemedColor(0);

    // the four corner points are projected so the ring follows the ground
    const int points = mCircle.mValue ? 24 : 4;
    ImVec2 previous{};
    bool hasPrevious = false;

    for (int i = 0; i <= points; ++i)
    {
        const float angle = static_cast<float>(i) / static_cast<float>(points) * 2.f * 3.14159265f;
        glm::vec3 world(pos.x + std::cos(angle) * range, pos.y - 1.f, pos.z + std::sin(angle) * range);

        ImVec2 screen{};
        if (!RenderUtils::worldToScreen(world, screen))
        {
            hasPrevious = false;
            continue;
        }

        if (hasPrevious) dl->AddLine(previous, screen, color, 1.6f);
        previous = screen;
        hasPrevious = true;
    }
}
