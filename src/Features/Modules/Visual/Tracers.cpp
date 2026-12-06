#include "Tracers.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <Utils/GameUtils/ActorUtils.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>
#include <Utils/MiscUtils/RenderUtils.hpp>

void Tracers::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Tracers::onRender>(this);
}

void Tracers::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Tracers::onRender>(this);
}

void Tracers::onRender(RenderEvent& event)
{
    auto* ci = ClientInstance::get();
    auto* player = ci ? ci->getLocalPlayer() : nullptr;
    if (!player) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const ImVec2 origin(screen.x * 0.5f, screen.y);
    const ImColor accent = ColorUtils::getThemedColor(0);

    for (auto* actor : ActorUtils::getActorList(!mMobs.mValue, true))
    {
        if (!actor || actor == player || !actor->isValid()) continue;
        if (actor->distanceTo(player) > mRange.mValue) continue;

        glm::vec3 chest = *actor->getPos();
        chest.y += 1.2f;

        ImVec2 pos{};
        if (!RenderUtils::worldToScreen(chest, pos)) continue;

        dl->AddLine(origin, pos, ImColor(accent.Value.x, accent.Value.y, accent.Value.z, 0.7f), 1.4f);
    }
}
