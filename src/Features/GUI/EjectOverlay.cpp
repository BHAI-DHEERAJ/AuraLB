#include <imgui_internal.h>
#include "EjectOverlay.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>

#include <AuraLB.hpp>
#include <Features/GUI/Notifier.hpp>
#include <Features/GUI/Theme.hpp>
#include <Utils/FontHelper.hpp>

namespace EjectOverlay
{
    namespace
    {
        constexpr float kHoldSeconds = 1.5f;
        float gHold = 0.f;   // 0 .. kHoldSeconds
        bool gFired = false;

        // Written by the window procedure thread, read by the render thread.
        std::atomic<bool> gCtrl{false};
        std::atomic<bool> gL{false};
    } // namespace

    bool isHolding()
    {
        return gCtrl.load(std::memory_order_relaxed) && gL.load(std::memory_order_relaxed);
    }

    void onKey(int vk, bool down)
    {
        switch (vk)
        {
        case VK_CONTROL:
        case VK_LCONTROL:
        case VK_RCONTROL:
            gCtrl.store(down, std::memory_order_relaxed);
            break;
        case 'L':
            gL.store(down, std::memory_order_relaxed);
            break;
        default:
            break;
        }
    }

    void reset()
    {
        gHold = 0.f;
        gFired = false;
        gCtrl.store(false, std::memory_order_relaxed);
        gL.store(false, std::memory_order_relaxed);
    }

    void onRender()
    {
        if (gFired) return;
        if (!ImGui::GetCurrentContext()) return;

        const bool holding = isHolding();
        const float dt = ImGui::GetIO().DeltaTime;

        if (holding) gHold = std::min(kHoldSeconds, gHold + dt);
        else gHold = std::max(0.f, gHold - dt * 3.f);

        if (gHold <= 0.001f) return;

        const float t = gHold / kHoldSeconds;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        ImFont* font = FontHelper::getFont(false, false, true);
        ImFont* bold = FontHelper::getFont(false, true, true);
        if (!bold) bold = font;
        if (!font) font = ImGui::GetFont();
        if (!dl || !font) return;
        ImGui::SetCurrentFont(font);

        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const ImVec2 center(screen.x * 0.5f, screen.y * 0.5f);

        // ease the pop in so the card does not flash on the first frame
        const float appear = Theme::clamp01(gHold / 0.25f);
        const float scale = 0.92f + 0.08f * appear;

        const float cardW = 320.f * scale;
        const float cardH = 132.f * scale;
        const ImVec4 card(center.x - cardW * 0.5f, center.y - cardH * 0.5f, center.x + cardW * 0.5f,
                          center.y + cardH * 0.5f);

        // dim the game a little so the card reads well over any scene
        dl->AddRectFilled(ImVec2(0, 0), screen, Theme::alpha(IM_COL32(4, 5, 10, 255), 0.45f * appear));

        dl->AddShadowRect(ImVec2(card.x, card.y), ImVec2(card.z, card.w), IM_COL32(0, 0, 0, 190), 60.f,
                          ImVec2(0, 10.f), 0, 16.f);
        Theme::rect(dl, card, Theme::alpha(Theme::ColPanel, appear), 16.f);
        Theme::stroke(dl, card, Theme::alpha(Theme::ColStroke, appear), 16.f);

        // ring
        const ImVec2 ringCenter(card.x + 54.f, (card.y + card.w) * 0.5f);
        const float radius = 26.f;
        dl->AddCircle(ringCenter, radius, Theme::alpha(Theme::ColTrack, appear), 48, 5.f);
        dl->PathClear();
        const int segments = std::max(2, static_cast<int>(48.f * t));
        for (int i = 0; i <= segments; ++i)
        {
            const float angle = -IM_PI * 0.5f + (static_cast<float>(i) / 48.f) * IM_PI * 2.f;
            dl->PathLineTo(ImVec2(ringCenter.x + std::cos(angle) * radius, ringCenter.y + std::sin(angle) * radius));
        }
        dl->PathStroke(Theme::alpha(Theme::lerpColor(Theme::ColAccent, Theme::ColRed, t), appear), 0, 5.f);

        // percentage in the middle of the ring
        const std::string percent = std::to_string(static_cast<int>(t * 100.f)) + "%";
        const ImVec2 percentSize = Theme::textSize(bold, 14.f, percent);
        Theme::text(dl, bold, 14.f, ImVec2(ringCenter.x - percentSize.x * 0.5f, ringCenter.y - 8.f),
                    Theme::alpha(Theme::ColText, appear), percent);

        // text block
        const float textX = card.x + 100.f;
        Theme::text(dl, bold, 21.f, ImVec2(textX, card.y + 32.f), Theme::alpha(Theme::ColText, appear), "Ejecting");
        Theme::text(dl, font, 13.f, ImVec2(textX, card.y + 58.f), Theme::alpha(Theme::ColTextDim, appear),
                    "Keep CTRL + L held to unload");
        Theme::text(dl, font, 12.f, ImVec2(textX, card.y + 78.f), Theme::alpha(Theme::ColTextFaint, appear),
                    "Release to cancel");

        // progress bar under the text
        const ImVec4 bar(textX, card.w - 26.f, card.z - 24.f, card.w - 22.f);
        Theme::rect(dl, bar, Theme::alpha(Theme::ColTrack, appear), 2.f);
        const ImVec4 fill(bar.x, bar.y, bar.x + (bar.z - bar.x) * t, bar.w);
        if (fill.z > fill.x + 0.5f)
        {
            dl->AddRectFilledMultiColor(ImVec2(fill.x, fill.y), ImVec2(fill.z, fill.w),
                                        Theme::alpha(Theme::ColAccent, appear), Theme::alpha(Theme::ColAccent2, appear),
                                        Theme::alpha(Theme::ColAccent2, appear), Theme::alpha(Theme::ColAccent, appear));
        }

        if (gHold >= kHoldSeconds)
        {
            gFired = true;
            Notifier::push("Ejecting AuraLB...", Notification::Type::Warning, 3.f);
            AuraLB::mRequestEject = true;
        }
    }
} // namespace EjectOverlay
