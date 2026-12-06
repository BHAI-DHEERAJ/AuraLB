#include <imgui_internal.h>
#include "Hud.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/Actor/Components/StateVectorComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void Hud::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Hud::onRender>(this);
}

void Hud::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Hud::onRender>(this);
}

void Hud::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float lineHeight = 16.f;

    std::vector<std::string> lines;
    if (mCoords.mValue)
    {
        const glm::vec3 pos = *player->getPos();
        char buffer[96];
        snprintf(buffer, sizeof(buffer), "XYZ  %.1f  %.1f  %.1f", pos.x, pos.y, pos.z);
        lines.emplace_back(buffer);
    }

    if (mSpeed.mValue)
    {
        float speed = 0.f;
        if (auto* state = player->getStateVectorComponent())
            speed = std::sqrt(state->mVelocity.x * state->mVelocity.x + state->mVelocity.z * state->mVelocity.z) * 20.f;
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "Speed  %.2f b/s", speed);
        lines.emplace_back(buffer);
    }

    if (mFps.mValue)
    {
        char buffer[64];
        snprintf(buffer, sizeof(buffer), "FPS  %d", static_cast<int>(ImGui::GetIO().Framerate));
        lines.emplace_back(buffer);
    }

    if (mDirection.mValue)
    {
        static const char* names[] = {"South", "South West", "West", "North West", "North", "North East", "East", "South East"};
        const glm::vec3 pos = *player->getPos();
        (void)pos;
        // player yaw is stored in degrees, -180..180
        float yaw = 0.f;
        if (auto* rotation = player->getActorRotationComponent()) yaw = rotation->mYaw;
        int index = static_cast<int>(std::round((yaw + 180.f) / 45.f)) % 8;
        if (index < 0) index += 8;
        lines.emplace_back(std::string("Facing  ") + names[index]);
    }

    if (lines.empty()) return;

    const float width = 190.f;
    const float height = lineHeight * static_cast<float>(lines.size()) + 12.f;
    const ImVec2 origin(screen.x - width - 10.f, 10.f);

    if (mBackground.mValue)
    {
        dl->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height), IM_COL32(10, 11, 16, 180), 6.f);
        dl->AddRectFilled(origin, ImVec2(origin.x + 2.5f, origin.y + height), ColorUtils::getThemedColor(0), 2.f);
    }

    float y = origin.y + 6.f;
    for (const auto& line : lines)
    {
        dl->AddText(font, 13.f, ImVec2(origin.x + 10.f, y), IM_COL32(232, 234, 242, 255), line.c_str());
        y += lineHeight;
    }
}
