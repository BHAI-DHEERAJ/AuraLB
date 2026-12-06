#include "Nametags.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/NametagRenderEvent.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/Actor/Actor.hpp>
#include <algorithm>

#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Inventory/Item.hpp>
#include <SDK/Minecraft/Inventory/ItemStack.hpp>
#include <SDK/Minecraft/Inventory/SimpleContainer.hpp>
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

        // Horion draws the armour line above the name
        if (mArmor.mValue)
        {
            auto* armour = actor->getArmorContainer();
            if (armour)
            {
                float x = screen.x - 20.f;
                for (int slot = 0; slot < 4; ++slot)
                {
                    auto* stack = armour->getItem(slot);
                    if (!stack || !stack->getItem()) continue;
                    const std::string label = stack->getItem()->mName;
                    if (label.empty()) continue;
                    dl->AddText(font, 11.f, ImVec2(x, screen.y - 34.f), IM_COL32(220, 220, 220, 235), label.c_str());
                    x += font->CalcTextSizeA(11.f, FLT_MAX, 0.f, label.c_str()).x + 4.f;
                }
            }
        }

        const ImVec2 size = font->CalcTextSizeA(13.f, FLT_MAX, 0.f, text.c_str());
        const ImVec2 pos2(screen.x - size.x * 0.5f, screen.y - size.y);

        const int bgAlpha = static_cast<int>(std::clamp(mOpacity.mValue, 0.f, 1.f) * 255.f);
        dl->AddRectFilled(ImVec2(pos2.x - 5.f, pos2.y - 3.f), ImVec2(pos2.x + size.x + 5.f, pos2.y + size.y + 3.f),
                          IM_COL32(10, 11, 16, bgAlpha), 0.f);
        dl->AddText(font, 13.f, ImVec2(pos2.x + 1.f, pos2.y + 1.f), IM_COL32(0, 0, 0, 200), text.c_str());
        dl->AddText(font, 13.f, pos2, accent, text.c_str());

        if (mUnderline.mValue)
            dl->AddLine(ImVec2(pos2.x, pos2.y + size.y + 1.f), ImVec2(pos2.x + size.x, pos2.y + size.y + 1.f), accent,
                        1.f);
    }
}
