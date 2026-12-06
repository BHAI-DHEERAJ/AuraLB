#include <imgui_internal.h>
#include "ESP.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/World/Level.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>
#include <spdlog/spdlog.h>
#include <Utils/MiscUtils/RenderUtils.hpp>

void ESP::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &ESP::onRender>(this);
}

void ESP::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &ESP::onRender>(this);
}

void ESP::onRender(RenderEvent& event)
{
    // One line in the console every second, so a broken world-to-screen shows
    // up immediately instead of silently drawing nothing.
    static uint64_t lastDebug = 0;
    if (mDebug.mValue && NOW - lastDebug > 1000)
    {
        lastDebug = NOW;
        const auto& t = RenderUtils::transform;
        spdlog::info("[ESP] origin=({:.2f},{:.2f},{:.2f}) fov=({:.4f},{:.4f}) res=({:.0f},{:.0f}) matrix[2]=({:.3f},{:.3f},{:.3f},{:.3f}) actors={}",
                     t.mOrigin.x, t.mOrigin.y, t.mOrigin.z, t.mFov.x, t.mFov.y, ImGui::GetIO().DisplaySize.x,
                     ImGui::GetIO().DisplaySize.y, t.mMatrix[2][0], t.mMatrix[2][1], t.mMatrix[2][2], t.mMatrix[2][3],
                     ActorUtils::getActorList(!mMobs.mValue, true).size());
    }

    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    // Horion colours its esp boxes by cycling the hue; both the rainbow switch
    // and the fixed themed colour go through the same variable here
    const ImColor accent = mRainbow.mValue ? ColorUtils::Rainbow(ImGui::GetTime() * 0.6f, 0.85f, 1.f, 0)
                                          : ColorUtils::getThemedColor(0);

    // MobEsp is Horion's switch for mobs; the older Mobs setting still works
    const bool mobs = mMobs.mValue || mMobEsp.mValue;

    for (auto* actor : ActorUtils::getActorList(!mobs, true))
    {
        if (!actor || actor == player) continue;
        if (!actor->isValid() || actor->getHealth() <= 0.f) continue;

        const float distance = actor->distanceTo(player);
        if (distance > mRange.mValue) continue;

        const glm::vec3 pos = *actor->getPos();
        const glm::vec3 top = pos + glm::vec3(0.f, 1.8f, 0.f);
        const glm::vec3 bottom = pos;

        ImVec2 screenTop{}, screenBottom{};
        if (!RenderUtils::worldToScreen(top, screenTop)) continue;
        if (!RenderUtils::worldToScreen(bottom, screenBottom)) continue;

        const float height = screenBottom.y - screenTop.y;
        if (height <= 1.f) continue;
        const float width = height * 0.55f;

        const ImVec4 box(screenBottom.x - width * 0.5f, screenTop.y, screenBottom.x + width * 0.5f, screenBottom.y);

        if (mBox.mValue)
        {
            if (m2d.mValue)
            {
                // Horion's 2d mode: a plain filled rectangle, no outline, no corners
                dl->AddRectFilled(ImVec2(box.x, box.y), ImVec2(box.z, box.w),
                                  ImU32(accent & ~IM_COL32_A_MASK) | (46u << IM_COL32_A_SHIFT));
                dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), accent, 0.f, 0, 1.f);
            }
            else
            {
                dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), IM_COL32(0, 0, 0, 200), 0.f, 0, 3.f);
                dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), accent, 0.f, 0, 1.4f);

                // corner accents
                const float len = std::min(width * 0.3f, height * 0.2f);
                dl->AddLine(ImVec2(box.x, box.y), ImVec2(box.x + len, box.y), accent, 2.f);
                dl->AddLine(ImVec2(box.x, box.y), ImVec2(box.x, box.y + len), accent, 2.f);
                dl->AddLine(ImVec2(box.z, box.w), ImVec2(box.z - len, box.w), accent, 2.f);
                dl->AddLine(ImVec2(box.z, box.w), ImVec2(box.z, box.w - len), accent, 2.f);
            }
        }

        if (mHealth.mValue)
        {
            const float health = actor->getHealth();
            const float maxHealth = actor->getMaxHealth() > 0.f ? actor->getMaxHealth() : 20.f;
            const float pct = std::clamp(health / maxHealth, 0.f, 1.f);
            const float barHeight = height * pct;
            const ImU32 healthColor = pct > 0.6f ? IM_COL32(96, 226, 168, 255)
                                                 : (pct > 0.3f ? IM_COL32(255, 206, 106, 255) : IM_COL32(255, 106, 122, 255));

            dl->AddRectFilled(ImVec2(box.x - 6.f, box.y), ImVec2(box.x - 3.f, box.w), IM_COL32(0, 0, 0, 180));
            dl->AddRectFilled(ImVec2(box.x - 6.f, box.w - barHeight), ImVec2(box.x - 3.f, box.w), healthColor);
        }

        if (mNametags.mValue)
        {
            std::string name = actor->getRawName();
            if (mDistance.mValue) name += "  " + std::to_string(static_cast<int>(distance)) + "m";

            const ImVec2 size = font->CalcTextSizeA(13.f, FLT_MAX, 0.f, name.c_str());
            const ImVec2 textPos(box.x + (box.z - box.x) * 0.5f - size.x * 0.5f, box.y - size.y - 3.f);
            dl->AddText(font, 13.f, ImVec2(textPos.x + 1.f, textPos.y + 1.f), IM_COL32(0, 0, 0, 210), name.c_str());
            dl->AddText(font, 13.f, textPos, accent, name.c_str());
        }
    }
}
