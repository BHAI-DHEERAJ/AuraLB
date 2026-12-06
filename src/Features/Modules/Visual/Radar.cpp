#include "Radar.hpp"

#include <cmath>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void Radar::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Radar::onRender>(this);
}

void Radar::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Radar::onRender>(this);
}

void Radar::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float radius = mSize.mValue;
    const ImVec2 center(screen.x * mPosX.mValue, screen.y * mPosY.mValue);

    dl->AddCircleFilled(center, radius, IM_COL32(10, 11, 16, 170), 64);
    dl->AddCircle(center, radius, IM_COL32(40, 42, 54, 255), 64, 1.5f);
    dl->AddCircle(center, radius * 0.5f, IM_COL32(40, 42, 54, 180), 64, 1.f);

    // the compass ring is rotated by the yaw so up is always where you look
    float yaw = 0.f;
    if (auto* rotation = player->getActorRotationComponent()) yaw = rotation->mYaw;

    dl->AddLine(ImVec2(center.x, center.y - radius), ImVec2(center.x, center.y - radius + 6.f),
                ColorUtils::getThemedColor(0), 2.f);

    const glm::vec3 playerPos = *player->getPos();
    const bool playerOnly = !mMobs.mValue;

    for (auto* actor : ActorUtils::getActorList(playerOnly, true))
    {
        if (!actor || actor == player || !actor->isValid()) continue;
        if (!mPlayers.mValue && actor->isPlayer()) continue;
        if (actor->getHealth() <= 0.f) continue;

        const glm::vec3 pos = *actor->getPos();
        const float dx = pos.x - playerPos.x;
        const float dz = pos.z - playerPos.z;
        const float distance = std::sqrt(dx * dx + dz * dz);
        if (distance > mRange.mValue) continue;

        // rotate the world offset into screen space, up is -y
        const float radians = static_cast<float>(yaw) * 3.14159265f / 180.f;
        const float rotatedX = dx * std::cos(radians) - dz * std::sin(radians);
        const float rotatedZ = dx * std::sin(radians) + dz * std::cos(radians);

        const float scale = radius / mRange.mValue;
        const ImVec2 dot(center.x - rotatedX * scale, center.y - rotatedZ * scale);

        const bool isPlayer = actor->isPlayer();
        const ImU32 color = isPlayer ? IM_COL32(255, 96, 96, 255) : IM_COL32(255, 196, 92, 255);
        dl->AddCircleFilled(dot, isPlayer ? 3.2f : 2.4f, color, 12);
    }
}
