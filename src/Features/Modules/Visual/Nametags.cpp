#include "Nametags.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/NametagRenderEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void Nametags::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Nametags::onRender>(this);
    gFeatureManager->mDispatcher->listen<NametagRenderEvent, &Nametags::onNametagRender>(this);
}

void Nametags::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Nametags::onRender>(this);
    gFeatureManager->mDispatcher->deafen<NametagRenderEvent, &Nametags::onNametagRender>(this);
}

void Nametags::onNametagRender(NametagRenderEvent& event)
{
    if (!mHideVanilla.mValue) return;
    event.cancel();
}

void Nametags::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    const ImColor accent = ColorUtils::getThemedColor(0);

    for (auto* actor : ActorUtils::getActorList(true, true))
    {
        if (!actor || actor == player || !actor->isValid()) continue;

        const float distance = actor->distanceTo(player);
        if (distance > mRange.mValue) continue;

        glm::vec3 pos = *actor->getPos();
        pos.y += 2.15f;

        ImVec2 screen{};
        if (!RenderUtils::worldToScreen(pos, screen)) continue;

        std::string text = actor->getRawName();
        if (mHealth.mValue)
            text += "  " + std::to_string(static_cast<int>(actor->getHealth())) + "hp";
        if (mDistance.mValue) text += "  " + std::to_string(static_cast<int>(distance)) + "m";

        const ImVec2 size = font->CalcTextSizeA(13.f, FLT_MAX, 0.f, text.c_str());
        const ImVec2 pos2(screen.x - size.x * 0.5f, screen.y - size.y);

        dl->AddRectFilled(ImVec2(pos2.x - 5.f, pos2.y - 3.f), ImVec2(pos2.x + size.x + 5.f, pos2.y + size.y + 3.f),
                          IM_COL32(10, 11, 16, 150), 4.f);
        dl->AddText(font, 13.f, ImVec2(pos2.x + 1.f, pos2.y + 1.f), IM_COL32(0, 0, 0, 200), text.c_str());
        dl->AddText(font, 13.f, pos2, accent, text.c_str());
    }
}
