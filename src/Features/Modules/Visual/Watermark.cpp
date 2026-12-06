#include <imgui_internal.h>
#include "Watermark.hpp"

#include <build_info.h>

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/FontHelper.hpp>

void Watermark::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Watermark::onRender>(this);
}

void Watermark::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Watermark::onRender>(this);
}

void Watermark::onRender(RenderEvent& event)
{
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImFont* font = ImGui::GetFont();
    if (!dl || !font) return;
    ImGui::SetCurrentFont(font);

    std::string text = "AuraLB";
    text += "  v";
    text += AURALB_VERSION;

    if (mFps.mValue)
    {
        text += "   ";
        text += std::to_string(static_cast<int>(ImGui::GetIO().Framerate));
        text += " fps";
    }

    ImVec2 screen = ImGui::GetIO().DisplaySize;
    if (auto* ci = ClientInstance::get())
        if (auto* gui = ci->getGuiData()) screen = ImVec2(gui->mResolution.x, gui->mResolution.y);

    const ImVec2 size = font->CalcTextSizeA(14.f, FLT_MAX, 0.f, text.c_str());
    const float padding = 8.f;
    const float w = size.x + padding * 2.f;
    const float h = size.y + padding * 1.4f;

    ImVec2 pos(8.f, 8.f);
    switch (mCorner.mValue)
    {
    case Corner::TopLeft: pos = ImVec2(8.f, 8.f); break;
    case Corner::TopRight: pos = ImVec2(screen.x - w - 8.f, 8.f); break;
    case Corner::BottomLeft: pos = ImVec2(8.f, screen.y - h - 8.f); break;
    case Corner::BottomRight: pos = ImVec2(screen.x - w - 8.f, screen.y - h - 8.f); break;
    }

    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), IM_COL32(10, 11, 16, 190), 6.f);
    dl->AddRectFilled(pos, ImVec2(pos.x + 2.5f, pos.y + h), IM_COL32(124, 92, 255, 255), 2.f);
    dl->AddText(font, 14.f, ImVec2(pos.x + padding, pos.y + padding * 0.6f), IM_COL32(240, 241, 246, 255), text.c_str());
}
