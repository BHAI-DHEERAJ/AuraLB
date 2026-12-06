#include <imgui_internal.h>
#include "Compass.hpp"

#include <cmath>
#include <cstdio>
#include <string>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/Actor/Components/ActorRotationComponent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <algorithm>

#include <Features/Modules/Visual/Waypoints.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

void Compass::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Compass::onRender>(this);
}

void Compass::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Compass::onRender>(this);
}

void Compass::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    auto* rotation = player->getActorRotationComponent();
    if (!rotation) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float width = mWidth.mValue;
    const float height = 22.f;
    const ImVec2 origin((screen.x - width) * 0.5f, mOffsetY.mValue);

    const int bgAlpha = static_cast<int>(std::clamp(mOpacity.mValue, 0.f, 1.f) * 255.f);
    dl->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height), IM_COL32(10, 11, 16, bgAlpha), 0.f);
    dl->PushClipRect(origin, ImVec2(origin.x + width, origin.y + height), true);

    // every 15 degrees is drawn, the label repeats every 90 degrees
    static const char* cardinals[] = {"S", "SW", "W", "NW", "N", "NE", "E", "SE"};
    const float yaw = rotation->mYaw;
    const float pixelsPerDegree = width / std::max(1.f, mRange.mValue);

    for (int degree = -180; degree <= 180; degree += 15)
    {
        const float difference = static_cast<float>(degree) - yaw;
        const float x = origin.x + width * 0.5f + difference * pixelsPerDegree;
        if (x < origin.x || x > origin.x + width) continue;

        const bool major = (degree % 90) == 0;
        const float tickHeight = major ? height * 0.45f : height * 0.25f;
        const ImU32 tickColor = major ? static_cast<ImU32>(ColorUtils::getThemedColor(0)) : IM_COL32(90, 92, 104, 255);
        dl->AddLine(ImVec2(x, origin.y + height - tickHeight), ImVec2(x, origin.y + height), tickColor,
                    major ? 1.6f : 1.f);

        if (!major) continue;

        int index = static_cast<int>(std::round((static_cast<float>(degree) + 180.f) / 45.f)) % 8;
        if (index < 0) index += 8;
        const std::string label = cardinals[index];
        const ImVec2 size = font->CalcTextSizeA(11.f, FLT_MAX, 0.f, label.c_str());
        dl->AddText(font, 11.f, ImVec2(x - size.x * 0.5f, origin.y + 2.f), IM_COL32(240, 241, 246, 255), label.c_str());
    }

    // the centre marker shows where you are looking right now
    dl->AddTriangleFilled(ImVec2(origin.x + width * 0.5f - 4.f, origin.y + height + 1.f),
                          ImVec2(origin.x + width * 0.5f + 4.f, origin.y + height + 1.f),
                          ImVec2(origin.x + width * 0.5f, origin.y + height - 5.f),
                          static_cast<ImU32>(ColorUtils::getThemedColor(0)));

    if (mDegrees.mValue)
    {
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%d", static_cast<int>(std::round(yaw)));
        const ImVec2 size = font->CalcTextSizeA(10.f, FLT_MAX, 0.f, buffer);
        dl->AddText(font, 10.f, ImVec2(origin.x + width * 0.5f - size.x * 0.5f, origin.y + height + 3.f),
                    IM_COL32(170, 172, 186, 255), buffer);
    }

    // Horion also marks the waypoints on the strip: a small tick at the bearing
    // of every stored waypoint
    if (mShowWaypoints.mValue && gFeatureManager && gFeatureManager->mModuleManager)
    {
        if (auto* waypoints = gFeatureManager->mModuleManager->getModule<Waypoints>())
        {
            auto* player = ClientInstance::get() ? ClientInstance::get()->getLocalPlayer() : nullptr;
            if (player)
            {
                const glm::vec3 originWorld = *player->getPos();
                for (const auto& [name, waypoint] : waypoints->getWaypoints())
                {
                    const float dx = waypoint.mPos.x - originWorld.x;
                    const float dz = waypoint.mPos.z - originWorld.z;
                    if (dx == 0.f && dz == 0.f) continue;

                    const float bearing = std::atan2(dz, dx) * (180.f / 3.14159265f) - 90.f;
                    float difference = bearing - yaw;
                    while (difference > 180.f) difference -= 360.f;
                    while (difference < -180.f) difference += 360.f;

                    const float x = origin.x + width * 0.5f + difference * pixelsPerDegree;
                    if (x < origin.x || x > origin.x + width) continue;

                    dl->AddCircleFilled(ImVec2(x, origin.y + height * 0.5f), 2.4f,
                                        static_cast<ImU32>(ColorUtils::getThemedColor(0.5f)));
                }
            }
        }
    }

    dl->PopClipRect();
}
