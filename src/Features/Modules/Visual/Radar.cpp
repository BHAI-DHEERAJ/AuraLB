#include "Radar.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <algorithm>

#include <Utils/MiscUtils/ColorUtils.hpp>

void Radar::onEnable() { gFeatureManager->mDispatcher->listen<RenderEvent, &Radar::onRender>(this); }

void Radar::onDisable() { gFeatureManager->mDispatcher->deafen<RenderEvent, &Radar::onRender>(this); }

//
// Horion's radar is a square: the player is the centre, up is where the camera
// looks, and every actor inside `zoom` blocks is a dot. The grid is drawn in
// thirds of the square, and the two opacities scale the plate and the dots.
//
void Radar::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float half = mSize.mValue;
    const ImVec2 centre(screen.x * mPosX.mValue, screen.y * mPosY.mValue);
    const ImVec2 min(centre.x - half, centre.y - half);
    const ImVec2 max(centre.x + half, centre.y + half);

    const int backgroundAlpha = static_cast<int>(std::clamp(mBackgroundOpacity.mValue, 0.f, 1.f) * 255.f);
    const int pixelAlpha = static_cast<int>(std::clamp(mPixelOpacity.mValue, 0.f, 1.f) * 255.f);

    dl->AddRectFilled(min, max, IM_COL32(10, 11, 16, backgroundAlpha));
    dl->AddRect(min, max, IM_COL32(48, 50, 62, 255), 0.f, 0, 1.5f);

    // Horion's grid: the two centre lines and the thirds
    if (mShowGrid.mValue)
    {
        const ImU32 grid = IM_COL32(48, 50, 62, 170);
        dl->AddLine(ImVec2(centre.x, min.y), ImVec2(centre.x, max.y), grid, 1.f);
        dl->AddLine(ImVec2(min.x, centre.y), ImVec2(max.x, centre.y), grid, 1.f);

        for (int i = 1; i < 3; ++i)
        {
            const float offset = half * (static_cast<float>(i) / 3.f);
            dl->AddLine(ImVec2(centre.x - offset, min.y), ImVec2(centre.x - offset, max.y), grid, 0.7f);
            dl->AddLine(ImVec2(centre.x + offset, min.y), ImVec2(centre.x + offset, max.y), grid, 0.7f);
            dl->AddLine(ImVec2(min.x, centre.y - offset), ImVec2(max.x, centre.y - offset), grid, 0.7f);
            dl->AddLine(ImVec2(min.x, centre.y + offset), ImVec2(max.x, centre.y + offset), grid, 0.7f);
        }
    }

    float yaw = 0.f;
    if (auto* rotation = player->getActorRotationComponent()) yaw = rotation->mYaw;

    const glm::vec3 playerPos = *player->getPos();
    const float zoom = std::max(1.f, mZoom.mValue);
    const float scale = half / zoom;
    const float dotSize = mPixelSize.mValue;

    for (auto* actor : ActorUtils::getActorList(!mMobs.mValue, true))
    {
        if (!actor || actor == player || !actor->isValid()) continue;
        if (actor->getHealth() <= 0.f) continue;

        const glm::vec3 pos = *actor->getPos();
        const float dx = pos.x - playerPos.x;
        const float dz = pos.z - playerPos.z;
        const float distance = std::sqrt(dx * dx + dz * dz);
        if (distance > zoom) continue;

        // up on the radar is the camera direction
        const float radians = yaw * 3.14159265f / 180.f;
        const float rotatedX = dx * std::cos(radians) - dz * std::sin(radians);
        const float rotatedZ = dx * std::sin(radians) + dz * std::cos(radians);

        const ImVec2 dot(centre.x - rotatedX * scale, centre.y - rotatedZ * scale);

        const bool isPlayer = actor->isPlayer();
        const ImU32 base = isPlayer ? IM_COL32(255, 96, 96, 255) : IM_COL32(255, 196, 92, 255);
        // the height difference tints the dot so a cave is distinguishable
        const float heightDelta = std::clamp((pos.y - playerPos.y) / 24.f, -0.5f, 0.5f);
        const ImU32 tint = ColorUtils::lerpColor(base,
                                                heightDelta < 0.f ? IM_COL32(90, 120, 255, 255)
                                                                  : IM_COL32(120, 255, 140, 255),
                                                std::fabs(heightDelta));
        const ImU32 colour = tint;
        dl->AddRectFilled(ImVec2(dot.x - dotSize * 0.5f, dot.y - dotSize * 0.5f),
                          ImVec2(dot.x + dotSize * 0.5f, dot.y + dotSize * 0.5f),
                          (colour & ~IM_COL32_A_MASK) | (static_cast<ImU32>(pixelAlpha) << IM_COL32_A_SHIFT));
    }

    // the player marker, in the middle, pointing where the camera looks
    dl->AddTriangleFilled(ImVec2(centre.x, centre.y - dotSize * 1.6f),
                          ImVec2(centre.x - dotSize, centre.y + dotSize),
                          ImVec2(centre.x + dotSize, centre.y + dotSize), ColorUtils::getThemedColor(0));
}
