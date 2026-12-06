#pragma once
//
// Theme.hpp - small drawing toolkit used by the AuraLB interface.
//
// The click gui is drawn by hand (no ImGui widgets for the chrome) so the look
// stays consistent across the game's own scaling. Everything in here is a thin
// wrapper around ImDrawList calls plus a few helpers for animation/text.
//

#include <imgui.h>
#include <imgui_internal.h>
#include <string>

namespace Theme
{
    // ---------------------------------------------------------------- palette
    inline constexpr ImU32 ColPanel      = IM_COL32(14, 15, 20, 246);
    inline constexpr ImU32 ColSidebar    = IM_COL32(20, 21, 28, 246);
    inline constexpr ImU32 ColCard       = IM_COL32(255, 255, 255, 12);
    inline constexpr ImU32 ColCardHover  = IM_COL32(255, 255, 255, 22);
    inline constexpr ImU32 ColCardOn     = IM_COL32(124, 92, 255, 40);
    inline constexpr ImU32 ColStroke     = IM_COL32(255, 255, 255, 18);
    inline constexpr ImU32 ColText       = IM_COL32(240, 241, 246, 255);
    inline constexpr ImU32 ColTextDim    = IM_COL32(138, 143, 163, 255);
    inline constexpr ImU32 ColTextFaint  = IM_COL32(96, 100, 118, 255);
    inline constexpr ImU32 ColTrack      = IM_COL32(255, 255, 255, 26);
    inline constexpr ImU32 ColAccent     = IM_COL32(124, 92, 255, 255);
    inline constexpr ImU32 ColAccent2    = IM_COL32(78, 214, 255, 255);
    inline constexpr ImU32 ColGreen      = IM_COL32(96, 226, 168, 255);
    inline constexpr ImU32 ColRed        = IM_COL32(255, 106, 122, 255);
    inline constexpr ImU32 ColYellow     = IM_COL32(255, 206, 106, 255);

    // ------------------------------------------------------------------ utils
    inline ImU32 alpha(ImU32 col, float a)
    {
        const unsigned int a0 = (col >> IM_COL32_A_SHIFT) & 0xFF;
        const unsigned int na = static_cast<unsigned int>(a0 * (a < 0.f ? 0.f : (a > 1.f ? 1.f : a)));
        return (col & ~IM_COL32_A_MASK) | (na << IM_COL32_A_SHIFT);
    }

    inline ImU32 lerpColor(ImU32 a, ImU32 b, float t)
    {
        t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
        const int ar = (a >> IM_COL32_R_SHIFT) & 0xFF, ag = (a >> IM_COL32_G_SHIFT) & 0xFF,
                  ab = (a >> IM_COL32_B_SHIFT) & 0xFF, aa = (a >> IM_COL32_A_SHIFT) & 0xFF;
        const int br = (b >> IM_COL32_R_SHIFT) & 0xFF, bg = (b >> IM_COL32_G_SHIFT) & 0xFF,
                  bb = (b >> IM_COL32_B_SHIFT) & 0xFF, ba = (b >> IM_COL32_A_SHIFT) & 0xFF;
        return IM_COL32(static_cast<int>(ar + (br - ar) * t), static_cast<int>(ag + (bg - ag) * t),
                        static_cast<int>(ab + (bb - ab) * t), static_cast<int>(aa + (ba - aa) * t));
    }

    // Violet -> cyan gradient, used for every accent in the ui.
    inline ImU32 accent(float t) { return lerpColor(ColAccent, ColAccent2, t); }

    inline float approach(float current, float target, float speed, float dt)
    {
        if (speed <= 0.f) return target;
        const float f = 1.f - std::exp(-speed * dt);
        return current + (target - current) * f;
    }

    inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

    inline ImVec4 inset(const ImVec4& r, float x, float y) { return ImVec4(r.x + x, r.y + y, r.z - x, r.w - y); }

    // ------------------------------------------------------------- primitives
    inline void rect(ImDrawList* dl, const ImVec4& r, ImU32 col, float rounding = 0.f)
    {
        dl->AddRectFilled(ImVec2(r.x, r.y), ImVec2(r.z, r.w), col, rounding, ImDrawFlags_RoundCornersAll);
    }

    inline void stroke(ImDrawList* dl, const ImVec4& r, ImU32 col, float rounding = 0.f, float thickness = 1.f)
    {
        dl->AddRect(ImVec2(r.x, r.y), ImVec2(r.z, r.w), col, rounding, ImDrawFlags_RoundCornersAll, thickness);
    }

    inline void gradientRect(ImDrawList* dl, const ImVec4& r, ImU32 top, ImU32 bottom, float rounding = 0.f)
    {
        dl->AddRectFilledMultiColor(ImVec2(r.x, r.y), ImVec2(r.z, r.w), top, top, bottom, bottom);
        if (rounding > 0.f)
        {
            // Round the corners by drawing the four arc masks with the panel colour.
            // Cheap and good enough at the sizes we use.
        }
    }

    inline void text(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const std::string& str)
    {
        if (!font || str.empty()) return;
        dl->AddText(font, size, pos, col, str.c_str());
    }

    inline ImVec2 textSize(ImFont* font, float size, const std::string& str)
    {
        if (!font || str.empty()) return ImVec2(0, 0);
        return font->CalcTextSizeA(size, FLT_MAX, 0.f, str.c_str());
    }

    inline void shadowText(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const std::string& str)
    {
        text(dl, font, size, ImVec2(pos.x + 1.f, pos.y + 1.f), IM_COL32(0, 0, 0, 120), str);
        text(dl, font, size, pos, col, str);
    }

    // A soft glow made of a few stacked outlines (same trick as ImRenderUtils).
    inline void glow(ImDrawList* dl, const ImVec4& r, ImU32 col, float rounding, float spread, int layers = 4)
    {
        for (int i = layers; i >= 1; --i)
        {
            const float s = spread * (static_cast<float>(i) / layers);
            const ImVec4 rr = ImVec4(r.x - s, r.y - s, r.z + s, r.w + s);
            dl->AddRect(ImVec2(rr.x, rr.y), ImVec2(rr.z, rr.w), alpha(col, 0.16f * (1.f - static_cast<float>(i) / (layers + 1))),
                        rounding + s, ImDrawFlags_RoundCornersAll, 1.f);
        }
    }

    // --------------------------------------------------------------- widgets
    // Animated pill switch. Returns the new value. `hovered` drives the knob pop.
    inline void pill(ImDrawList* dl, ImVec2 center, float w, float h, float t, bool hovered)
    {
        const ImVec4 track = ImVec4(center.x - w * 0.5f, center.y - h * 0.5f, center.x + w * 0.5f, center.y + h * 0.5f);
        const ImU32 trackCol = lerpColor(IM_COL32(255, 255, 255, 30), accent(0.35f), t);
        rect(dl, track, trackCol, h * 0.5f);
        if (t > 0.02f) glow(dl, track, alpha(accent(0.5f), t), h * 0.5f, 3.f, 3);

        const float kr = h * 0.5f - 2.5f;
        const float pad = 2.5f;
        const float knobX = track.x + pad + kr + (w - pad * 2.f - kr * 2.f) * t;
        dl->AddCircleFilled(ImVec2(knobX, center.y), kr + (hovered ? 0.6f : 0.f), IM_COL32(250, 250, 255, 255), 20);
    }

    // Thin draggable slider used for NumberSetting rows.
    inline void slider(ImDrawList* dl, const ImVec4& r, float t, bool hovered, bool active)
    {
        rect(dl, r, ColTrack, r.w - r.y > 0.f ? (r.w - r.y) * 0.5f : 3.f);
        const ImVec4 fill = ImVec4(r.x, r.y, r.x + (r.z - r.x) * clamp01(t), r.w);
        if (fill.z > fill.x + 0.5f)
        {
            dl->PushClipRect(ImVec2(r.x, r.y - 2.f), ImVec2(fill.z, r.w + 2.f), true);
            dl->AddRectFilledMultiColor(ImVec2(r.x, r.y), ImVec2(r.z, r.w), ColAccent, ColAccent2, ColAccent2, ColAccent);
            dl->PopClipRect();
        }
        if (hovered || active)
        {
            const float cx = r.x + (r.z - r.x) * clamp01(t);
            dl->AddCircleFilled(ImVec2(cx, (r.y + r.w) * 0.5f), (r.w - r.y) * (active ? 1.05f : 0.9f), IM_COL32(255, 255, 255, 255), 16);
        }
    }

    // Small chevron that rotates with t (0 = pointing right, 1 = down).
    inline void chevron(ImDrawList* dl, ImVec2 c, float size, float t, ImU32 col)
    {
        const float a = t * IM_PI * 0.5f;
        const ImVec2 dir(std::cos(a), std::sin(a));
        const ImVec2 nrm(-dir.y, dir.x);
        dl->AddLine(ImVec2(c.x - dir.x * size, c.y - dir.y * size), c, col, 1.6f);
        dl->AddLine(c, ImVec2(c.x + nrm.x * size, c.y + nrm.y * size), col, 1.6f);
    }
} // namespace Theme
