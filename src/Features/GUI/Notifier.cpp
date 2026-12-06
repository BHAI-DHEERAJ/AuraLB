#include <imgui_internal.h>
#include "Notifier.hpp"

#include <algorithm>
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

#include <Features/GUI/Theme.hpp>
#include <Utils/FontHelper.hpp>

namespace Notifier
{
    namespace
    {
        struct Toast
        {
            std::string mText;
            Notification::Type mType = Notification::Type::Info;
            float mLife = 5.f;   // total seconds
            float mAge = 0.f;     // seconds alive
            float mSlide = 0.f;   // 0 hidden .. 1 fully in
        };

        std::vector<Toast> gToasts;
        // Notifications are pushed from the tick thread while the render thread
        // walks the list, so every access goes through this lock.
        std::mutex gMutex;
        constexpr size_t kMaxToasts = 6;
        constexpr float kWidth = 300.f;
        constexpr float kPadX = 14.f;
        constexpr float kPadY = 11.f;
        constexpr float kGap = 8.f;

        ImU32 accentFor(Notification::Type type)
        {
            switch (type)
            {
            case Notification::Type::Warning: return Theme::ColYellow;
            case Notification::Type::Error: return Theme::ColRed;
            default: return Theme::ColAccent;
            }
        }

        // Breaks a long message into lines that fit the toast width.
        std::vector<std::string> wrap(ImFont* font, float size, const std::string& text, float maxWidth)
        {
            std::vector<std::string> lines;
            std::string current;
            std::string word;

            auto flushWord = [&]() {
                if (word.empty()) return;
                const std::string candidate = current.empty() ? word : current + " " + word;
                if (Theme::textSize(font, size, candidate).x > maxWidth && !current.empty())
                {
                    lines.push_back(current);
                    current = word;
                }
                else
                {
                    current = candidate;
                }
                word.clear();
            };

            for (const char c : text)
            {
                if (c == '\n')
                {
                    flushWord();
                    lines.push_back(current);
                    current.clear();
                    continue;
                }
                if (c == ' ')
                {
                    flushWord();
                    continue;
                }
                word.push_back(c);
            }
            flushWord();
            if (!current.empty()) lines.push_back(current);
            if (lines.empty()) lines.emplace_back("");
            return lines;
        }
    } // namespace

    void init()
    {
        std::lock_guard<std::mutex> lock(gMutex);
        gToasts.clear();
    }

    void shutdown()
    {
        std::lock_guard<std::mutex> lock(gMutex);
        gToasts.clear();
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(gMutex);
        gToasts.clear();
    }

    bool isVisible()
    {
        std::lock_guard<std::mutex> lock(gMutex);
        return !gToasts.empty();
    }

    void push(const std::string& message, Notification::Type type, float duration)
    {
        std::lock_guard<std::mutex> lock(gMutex);

        // Nothing is queued before the interface has drawn a frame: the render
        // path is where the font atlas gets built, and a toast measured with a
        // missing font is what produced the oversized dark boxes.
        if (!ImGui::GetCurrentContext()) return;
        if (ImGui::GetIO().Fonts == nullptr || ImGui::GetIO().Fonts->Fonts.empty()) return;

        // the same message twice in a row only refreshes the existing toast
        for (auto& toast : gToasts)
        {
            if (toast.mText == message)
            {
                toast.mAge = 0.f;
                toast.mLife = duration > 0.f ? duration : toast.mLife;
                return;
            }
        }

        Toast toast;
        toast.mText = message;
        toast.mType = type;
        toast.mLife = duration > 0.f ? duration : 5.f;
        toast.mAge = 0.f;
        gToasts.push_back(std::move(toast));

        // keep the newest ones, drop the oldest
        while (gToasts.size() > kMaxToasts) gToasts.erase(gToasts.begin());
    }

    void onRender()
    {
        std::lock_guard<std::mutex> lock(gMutex);
        if (gToasts.empty()) return;
        if (!ImGui::GetCurrentContext()) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        ImFont* font = FontHelper::getFont(false, false, true);
        if (!font) font = FontHelper::getFont(false, false, false);
        if (!font) font = ImGui::GetFont();
        if (!dl || !font) return;
        if (font->ContainerAtlas == nullptr) return;
        ImGui::SetCurrentFont(font);

        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const float dt = ImGui::GetIO().DeltaTime;

        // newest toast sits on top, so walk backwards from the right edge
        float y = 96.f;
        for (int i = static_cast<int>(gToasts.size()) - 1; i >= 0; --i)
        {
            Toast& toast = gToasts[i];
            toast.mAge += dt;

            const float fadeIn = std::min(1.f, toast.mAge / 0.22f);
            const float fadeOut = std::min(1.f, std::max(0.f, (toast.mLife - toast.mAge) / 0.45f));
            const float life = std::min(fadeIn, fadeOut);
            toast.mSlide = Theme::approach(toast.mSlide, 1.f, 16.f, dt);

            if (toast.mAge >= toast.mLife || life <= 0.001f)
            {
                gToasts.erase(gToasts.begin() + i);
                continue;
            }

            const auto lines = wrap(font, 13.f, toast.mText, kWidth - kPadX * 2.f - 12.f);
            const float lineHeight = 17.f;
            const float height = kPadY * 2.f + lineHeight * static_cast<float>(lines.size());

            // slides in from the right while fading
            const float offset = (1.f - toast.mSlide) * 26.f;
            const ImVec4 box = ImVec4(screen.x - kWidth - 16.f + offset, y, screen.x - 16.f + offset, y + height);

            dl->AddShadowRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), Theme::alpha(IM_COL32(0, 0, 0, 170), life),
                              30.f, ImVec2(0, 6.f), 0, 10.f);
            Theme::rect(dl, box, Theme::alpha(Theme::ColPanel, 0.97f * life), 10.f);
            Theme::stroke(dl, box, Theme::alpha(Theme::ColStroke, life), 10.f);

            // the accent bar on the left says which kind of toast this is
            const ImU32 accent = accentFor(toast.mType);
            dl->PushClipRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), true);
            dl->AddRectFilled(ImVec2(box.x, box.y), ImVec2(box.x + 3.f, box.w), Theme::alpha(accent, life), 2.f);
            dl->PopClipRect();

            float textY = box.y + kPadY - 1.f;
            for (const auto& line : lines)
            {
                Theme::text(dl, font, 13.f, ImVec2(box.x + kPadX, textY), Theme::alpha(Theme::ColText, life), line);
                textY += lineHeight;
            }

            // a thin progress line drains with the lifetime
            const float progress = std::clamp(1.f - toast.mAge / toast.mLife, 0.f, 1.f);
            dl->AddRectFilled(ImVec2(box.x + kPadX, box.w - 2.5f),
                              ImVec2(box.x + kPadX + (kWidth - kPadX * 2.f) * progress, box.w - 1.f),
                              Theme::alpha(accent, life * 0.8f));

            y += height + kGap;
        }
    }
} // namespace Notifier
