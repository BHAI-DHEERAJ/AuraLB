#include "Waypoints.hpp"

#include <algorithm>

#include <imgui.h>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void Waypoints::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Waypoints::onRender>(this);
}

void Waypoints::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Waypoints::onRender>(this);
}

bool Waypoints::add(const std::string& name, const glm::vec3& pos, int dimension)
{
    if (mWaypoints.contains(name)) return false;
    mWaypoints.emplace(name, Waypoint{pos, dimension});
    return true;
}

bool Waypoints::remove(const std::string& name) { return mWaypoints.erase(name) > 0; }

void Waypoints::onRender(RenderEvent& event)
{
    if (mWaypoints.empty()) return;

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const glm::vec3 eye = *player->getPos();
    // the dimension is not exposed on the player in this sdk; 0 is overworld and
    // the scaling below assumes that, the same way Horion does for a cross
    // dimension waypoint
    constexpr int currentDimension = 0;

    for (auto& [name, waypoint] : mWaypoints)
    {
        glm::vec3 pos = waypoint.mPos;
        int dimension = waypoint.mDimension;

        if (!mInterdimensional.mValue && currentDimension != dimension) continue;

        if (currentDimension == 1 && dimension == 0)
        {
            pos.x /= 8.f;
            pos.z /= 8.f;
        }
        else if (currentDimension == 0 && dimension == 1)
        {
            pos.x *= 8.f;
            pos.z *= 8.f;
        }

        const float distance = glm::distance(pos, eye);

        std::string text = name + " (" + std::to_string(static_cast<int>(distance)) + "m";
        if (currentDimension != dimension)
            text += dimension == 0 ? ", overworld)" : ", nether)";
        else
            text += ")";

        if (mShowCoordinates.mValue)
            text += " [" + std::to_string(static_cast<int>(pos.x)) + ", " +
                    std::to_string(static_cast<int>(pos.y)) + ", " + std::to_string(static_cast<int>(pos.z)) + "]";

        ImVec2 screen{};
        if (!RenderUtils::worldToScreen(pos, screen)) continue;

        // Horion fades the label once the waypoint leaves the middle of the view
        float alpha = 1.f;
        if (distance > 30.f)
        {
            const ImVec2 centre(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
            const float offset = std::sqrt((screen.x - centre.x) * (screen.x - centre.x) +
                                           (screen.y - centre.y) * (screen.y - centre.y));
            const float t = std::clamp(offset / (ImGui::GetIO().DisplaySize.x * 0.4f), 0.f, 1.f);
            alpha = std::clamp(1.f - t, 0.3f, 1.f);
        }

        const float scale = std::clamp(mSize.mValue * 14.f, 10.f, 28.f);
        const ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(scale, FLT_MAX, 0.f, text.c_str());

        // a dark plate behind the text keeps it readable against any sky
        dl->AddRectFilled(ImVec2(screen.x - textSize.x * 0.5f - 4.f, screen.y - textSize.y - 4.f),
                          ImVec2(screen.x + textSize.x * 0.5f + 4.f, screen.y + 2.f),
                          IM_COL32(12, 12, 14, static_cast<int>(160 * alpha)), 4.f);
        dl->AddText(ImGui::GetFont(), scale, ImVec2(screen.x - textSize.x * 0.5f, screen.y - textSize.y),
                    IM_COL32(120, 220, 255, static_cast<int>(255 * alpha)), text.c_str());
        dl->AddCircleFilled(ImVec2(screen.x, screen.y + 8.f), 3.f,
                            IM_COL32(120, 220, 255, static_cast<int>(220 * alpha)));
    }
}
