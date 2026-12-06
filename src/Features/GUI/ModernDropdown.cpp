//
// ModernDropdown.cpp - the dropdown click gui.
//
// Everything is drawn on the background draw list with the same primitive
// helpers the rest of the client uses. Per frame:
//
//   1. lay the panels out (once, then wherever the user dragged them)
//   2. resolve the scroll of each panel that the mouse is over
//   3. draw the header, the module rows and the expanded settings
//   4. handle the clicks after drawing, so the rows that were drawn react
//
// Every panel is clipped to the bottom half of the screen when extended, which
// is what keeps a long category from spilling over the game.
//

#include "ModernDropdown.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include <Features/FeatureManager.hpp>
#include <Features/GUI/ClickGui.hpp>
#include <Features/GUI/Notifier.hpp>
#include <Features/GUI/Theme.hpp>
#include <Features/Modules/Module.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <Features/Modules/Setting.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

#include <chrono>

namespace ModernGui
{
    int gDraggingPanel = -1;

    namespace
    {
        // ------------------------------------------------------------ geometry
        constexpr float kCardW = 200.f;
        constexpr float kHeaderH = 30.f;
        constexpr float kRowH = 30.f;
        constexpr float kGap = 40.f;
        constexpr float kRadius = 14.f;
        constexpr float kTop = kGap * 2.f;

        constexpr float kTextSize = 14.f;
        constexpr float kSmallText = 12.f;

        // ------------------------------------------------------------- palette
        // Solstice's flat dark set: a near black card, a slightly lighter row,
        // and the theme accent for anything that is on.
        inline constexpr ImU32 kRow = IM_COL32(26, 26, 26, 255);
        inline constexpr ImU32 kRowHover = IM_COL32(34, 34, 34, 255);
        inline constexpr ImU32 kSettingRow = IM_COL32(30, 30, 30, 255);
        inline constexpr ImU32 kText = IM_COL32(240, 240, 240, 255);
        inline constexpr ImU32 kTextDim = IM_COL32(150, 150, 155, 255);
        inline constexpr ImU32 kTextFaint = IM_COL32(105, 105, 112, 255);

        // -------------------------------------------------------------- state
        std::vector<Panel> gPanels;
        bool gLaidOut = false;

        // binding / editing
        Module* gBindModule = nullptr;
        Setting* gEditingText = nullptr;
        std::string gEditBuffer;

        // per row animation
        std::map<std::string, float> gExpand; // module settings open 0..1
        std::map<std::string, float> gSwitch; // pill switch 0..1

        std::string gTooltip;
        std::string gLastTooltip;
        std::chrono::steady_clock::time_point gTooltipPushed{};

        ImFont* font() { return FontHelper::getFont(false, false, true); }

        ImVec2 screenSize()
        {
            if (auto* ci = ClientInstance::get())
                if (auto* gui = ci->getGuiData())
                    return ImVec2(gui->mResolution.x, gui->mResolution.y);
            return ImGui::GetIO().DisplaySize;
        }

        // The game pointer can be stale while it boots, every use is guarded.
        template <typename F>
        void safeGame(F&& fn)
        {
            __try
            {
                fn();
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                spdlog::error("[Dropdown] a game call raised an access violation");
            }
        }

        float dt() { return ImGui::GetIO().DeltaTime; }

        bool mouseIn(const ImVec4& r)
        {
            const ImVec2 p = ImGui::GetIO().MousePos;
            return p.x >= r.x && p.y >= r.y && p.x < r.z && p.y < r.w;
        }

        float approach(float current, float target, float speed)
        {
            return MathUtils::animate(target, current, std::clamp(dt() * speed, 0.f, 1.f));
        }

        ModuleManager* modules()
        {
            if (!gFeatureManager || !gFeatureManager->mModuleManager) return nullptr;
            return gFeatureManager->mModuleManager.get();
        }

        std::vector<std::shared_ptr<Module>> categoryModules(int category)
        {
            std::vector<std::shared_ptr<Module>> out;
            auto* mm = modules();
            if (!mm) return out;
            for (auto& mod : mm->getModules())
            {
                if (!mod || mod->mHidden) continue;
                if (static_cast<int>(mod->mCategory) != category) continue;
                out.push_back(mod);
            }
            return out;
        }

        std::string keyName(int vk)
        {
            if (vk == 0 || vk == -1) return "none";
            if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
            if (vk >= '0' && vk <= '9') return std::string(1, static_cast<char>(vk));
            if (vk >= 'A' && vk <= 'Z') return std::string(1, static_cast<char>(vk));
            switch (vk)
            {
            case VK_SPACE: return "SPACE";
            case VK_TAB: return "TAB";
            case VK_SHIFT: return "SHIFT";
            case VK_CONTROL: return "CTRL";
            case VK_MENU: return "ALT";
            default: return "K" + std::to_string(vk);
            }
        }

        // Height of a module row with its settings, in full open state.
        float settingsHeight(const Module* mod)
        {
            float h = 0.f;
            for (const auto* s : mod->mSettings)
            {
                if (!s || !s->mIsVisible()) continue;
                h += kRowH;
                if (s->mType == SettingType::Enum && s->enumExtended)
                    h += kRowH * static_cast<float>(reinterpret_cast<const EnumSetting*>(s)->mValues.size()) *
                         s->enumSlide;
            }
            return h;
        }

        // ------------------------------------------------------------- widgets
        // The pill switch Solstice draws on the right of every module row.
        void drawSwitch(ImDrawList* dl, ImVec4 r, float t, float alpha)
        {
            const float h = r.w - r.y;
            const float w = h * 1.8f;
            r.z = r.x + w;
            const float round = h * 0.5f;
            dl->AddRectFilled(ImVec2(r.x, r.y), ImVec2(r.z, r.w), Theme::alpha(IM_COL32(46, 46, 46, 255), alpha), round);
            if (t > 0.01f)
                dl->AddRectFilled(ImVec2(r.x, r.y), ImVec2(r.z, r.w), Theme::alpha(Theme::ColAccent, alpha * 0.9f), round);
            const float cx = r.x + round + (w - h) * std::clamp(t, 0.f, 1.f);
            dl->AddCircleFilled(ImVec2(cx, r.y + round), round - 2.5f,
                                Theme::alpha(t > 0.5f ? IM_COL32(255, 255, 255, 255) : IM_COL32(150, 150, 150, 255), alpha),
                                24);
        }

        // A thin slider track with a knob, used by NumberSetting.
        void drawSlider(ImDrawList* dl, ImVec4 track, float t, bool hovered, float alpha)
        {
            t = std::clamp(t, 0.f, 1.f);
            const float cy = (track.y + track.w) * 0.5f;
            dl->AddRectFilled(ImVec2(track.x, cy - 1.5f), ImVec2(track.z, cy + 1.5f), Theme::alpha(IM_COL32(48, 48, 48, 255), alpha), 2.f);
            dl->AddRectFilled(ImVec2(track.x, cy - 1.5f), ImVec2(track.x + (track.z - track.x) * t, cy + 1.5f),
                              Theme::alpha(Theme::ColAccent, alpha), 2.f);
            const float kx = track.x + (track.z - track.x) * t;
            dl->AddCircleFilled(ImVec2(kx, cy), hovered ? 5.5f : 4.5f, Theme::alpha(IM_COL32(245, 245, 250, 255), alpha), 20);
        }
    } // namespace

    // -------------------------------------------------------------- lifecycle
    void init()
    {
        gPanels.clear();
        gLaidOut = false;
        gDraggingPanel = -1;
        gBindModule = nullptr;
        gEditingText = nullptr;
        gEditBuffer.clear();
        gExpand.clear();
        gSwitch.clear();
    }

    void shutdown() { init(); }

    bool isBinding() { return gBindModule != nullptr || gEditingText != nullptr; }

    void cancelBinding()
    {
        gBindModule = nullptr;
        gEditingText = nullptr;
    }

    void resetLayout()
    {
        gPanels.clear();
        gLaidOut = false;
        gDraggingPanel = -1;
    }

    // ------------------------------------------------------------------ input
    bool onKey(int vk, bool down)
    {
        // typing into a text row
        if (gEditingText)
        {
            if (!down) return true;
            if (vk == VK_RETURN || vk == VK_ESCAPE)
            {
                gEditingText = nullptr;
                return true;
            }
            auto* str = dynamic_cast<StringSetting*>(gEditingText);
            if (vk == VK_BACK)
            {
                if (!gEditBuffer.empty()) gEditBuffer.pop_back();
                if (str) str->mValue = gEditBuffer;
                return true;
            }
            const bool printable = (vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || vk == VK_SPACE ||
                                   vk == VK_OEM_PERIOD || vk == VK_OEM_COMMA || vk == VK_OEM_MINUS || vk == VK_OEM_1 ||
                                   vk == VK_OEM_2 || vk == VK_OEM_3 || vk == VK_OEM_4 || vk == VK_OEM_5 || vk == VK_OEM_6 ||
                                   vk == VK_OEM_7 || vk == VK_OEM_PLUS;
            if (printable && gEditBuffer.size() < 96)
            {
                const char c = vk == VK_SPACE ? ' ' : static_cast<char>(vk);
                gEditBuffer.push_back(c);
                if (str) str->mValue = gEditBuffer;
            }
            return true;
        }

        // waiting for a bind
        if (gBindModule)
        {
            if (!down) return true;
            if (vk == VK_ESCAPE || vk == VK_DELETE || vk == VK_BACK) gBindModule->mKey = 0;
            else if (vk != ClickGui::gSettings.mKey) gBindModule->mKey = vk;
            gBindModule = nullptr;
            return true;
        }

        return false;
    }

    // ----------------------------------------------------------------- render
    void onRender(float animation, float inScale, int scrollDirection, float blur, float midclickRounding)
    {
        if (!ImGui::GetCurrentContext()) return;
        auto* mm = modules();
        if (!mm) return;

        ImFont* f = font();
        if (!f) return;
        if (f->ContainerAtlas == nullptr) return;
        ImGui::SetCurrentFont(f);

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        const ImVec2 screen = screenSize();
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const float anim = std::clamp(animation, 0.f, 1.f);
        if (anim < 0.002f) return;

        gTooltip.clear();

        const int categoryCount = static_cast<int>(ModuleCategoryNames.size());

        // --------------------------------------------------------------- layout
        if (!gLaidOut)
        {
            gPanels.assign(static_cast<size_t>(categoryCount), Panel{});
            const float totalW = categoryCount * kCardW + (categoryCount - 1) * kGap;
            float x = (screen.x - totalW) * 0.5f;
            for (auto& panel : gPanels)
            {
                panel.mX = std::round(x);
                panel.mY = kTop;
                x += kCardW + kGap;
            }
            gLaidOut = true;
        }

        // ---------------------------------------------------------- backdrop
        dl->AddRectFilled(ImVec2(0, 0), screen, IM_COL32(0, 0, 0, static_cast<int>(255 * anim * 0.36f)));
        if (blur > 0.05f)
            ImRenderUtils::addBlur(ImVec4(0.f, 0.f, screen.x, screen.y), anim * blur, 0);

        // the accent glow rising from the bottom of the screen
        {
            const float startY = MathUtils::lerp(screen.y, screen.y - screen.y / 3.f, inScale);
            Theme::gradientRect(dl, ImVec4(0, startY, screen.x, screen.y), Theme::alpha(Theme::ColAccent, 0.22f * anim),
                                Theme::alpha(Theme::ColAccent, 0.f));
        }

        // ------------------------------------------------------------- panels
        for (int i = 0; i < categoryCount && i < static_cast<int>(gPanels.size()); ++i)
        {
            Panel& panel = gPanels[i];
            const auto mods = categoryModules(i);
            const ImVec2 centre(screen.x * 0.5f, screen.y * 0.5f);

            // scale the whole card around the screen centre while opening
            auto scaled = [&](const ImVec4& r) {
                return ImVec4(centre.x + (r.x - centre.x) * inScale, centre.y + (r.y - centre.y) * inScale,
                              centre.x + (r.z - centre.x) * inScale, centre.y + (r.w - centre.y) * inScale);
            };

            const ImVec4 header = scaled(ImVec4(panel.mX, panel.mY, panel.mX + kCardW, panel.mY + kHeaderH));

            // total height with the current expansion, used for clipping + scroll
            float bodyH = 0.f;
            for (const auto& m : mods)
            {
                if (!m) continue;
                bodyH += kRowH;
                bodyH += settingsHeight(m.get()) * gExpand[m->mName];
            }

            const float viewH = std::max(0.f, screen.y - panel.mY - kHeaderH - 8.f);
            const float panelH = std::min(bodyH, viewH);

            const ImVec4 body = scaled(ImVec4(panel.mX, panel.mY + kHeaderH, panel.mX + kCardW,
                                              panel.mY + kHeaderH + (panel.mExtended ? panelH : 0.f)));

            // scrolling
            if (mouseIn(scaled(ImVec4(panel.mX, panel.mY, panel.mX + kCardW, panel.mY + kHeaderH + panelH))) &&
                panel.mExtended && gDraggingPanel < 0)
            {
                if (scrollDirection > 0) panel.mScrollTarget += kRowH;
                else if (scrollDirection < 0) panel.mScrollTarget -= kRowH;
                panel.mScrollTarget = std::clamp(panel.mScrollTarget, 0.f, std::max(0.f, bodyH - panelH));
            }
            if (!panel.mExtended) panel.mScrollTarget = 0.f;
            panel.mScroll = approach(panel.mScroll, panel.mScrollTarget, 18.f);

            const float scale = inScale;
            const ImU32 accent = Theme::ColAccent;

            // card background (header + body as one rounded shape)
            if (panel.mExtended && panelH > 1.f)
            {
                dl->AddRectFilled(ImVec2(header.x, header.y), ImVec2(header.z, body.w),
                                  IM_COL32(22, 22, 22, static_cast<int>(255 * anim)), kRadius,
                                  ImDrawFlags_RoundCornersBottom);
            }
            dl->AddRectFilled(ImVec2(header.x, header.y), ImVec2(header.z, header.w),
                              IM_COL32(24, 24, 24, static_cast<int>(255 * anim)), kRadius,
                              panel.mExtended ? ImDrawFlags_RoundCornersTop : ImDrawFlags_RoundCornersAll);

            // accent line on the header, like Solstice's themed category bar
            dl->AddRectFilled(ImVec2(header.x + 12.f, header.w - 2.5f), ImVec2(header.z - 12.f, header.w - 1.5f),
                              Theme::alpha(accent, anim * 0.55f));

            Theme::text(dl, f, kTextSize, ImVec2(header.x + 12.f, header.y + kHeaderH * 0.5f - 9.f),
                        Theme::alpha(kText, anim), ModuleCategoryNames[i]);

            // a chevron on the right shows the extended state
            {
                const float cx = header.z - 16.f, cy = header.y + kHeaderH * 0.5f;
                if (panel.mExtended)
                    dl->AddTriangleFilled(ImVec2(cx - 4.f, cy + 2.f), ImVec2(cx + 4.f, cy + 2.f), ImVec2(cx, cy - 3.f),
                                          Theme::alpha(kTextDim, anim));
                else
                    dl->AddTriangleFilled(ImVec2(cx - 4.f, cy - 2.f), ImVec2(cx + 4.f, cy - 2.f), ImVec2(cx, cy + 3.f),
                                          Theme::alpha(kTextDim, anim));
            }

            // header click: extend / collapse, and start a drag
            if (mouseIn(header) && gDraggingPanel < 0)
            {
                if (ImGui::IsMouseClicked(0))
                {
                    panel.mDragging = true;
                    gDraggingPanel = i;
                    panel.mDragOffset = ImVec2(mouse.x - panel.mX, mouse.y - panel.mY);
                }
                if (ImGui::IsMouseClicked(1))
                {
                    panel.mExtended = !panel.mExtended;
                    if (!panel.mExtended) panel.mScrollTarget = 0.f;
                }
            }

            // end a drag
            if (panel.mDragging && !ImGui::IsMouseDown(0))
            {
                panel.mDragging = false;
                if (gDraggingPanel == i) gDraggingPanel = -1;
            }
            if (panel.mDragging)
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                panel.mX = mouse.x - panel.mDragOffset.x;
                panel.mY = mouse.y - panel.mDragOffset.y;
                panel.mX = std::clamp(panel.mX, 0.f, std::max(0.f, screen.x - kCardW));
                panel.mY = std::clamp(panel.mY, 0.f, std::max(0.f, screen.y - kHeaderH - 20.f));
            }

            if (!panel.mExtended || panelH < 1.f) continue;

            // --------------------------------------------------------- body
            dl->PushClipRect(ImVec2(body.x, body.y), ImVec2(body.z, body.w), true);

            float y = body.y - panel.mScroll * scale;
            for (size_t mi = 0; mi < mods.size(); ++mi)
            {
                const auto& mod = mods[mi];
                if (!mod) continue;

                const bool last = mi + 1 == mods.size();
                ImVec4 row = scaled(ImVec4(panel.mX, 0.f, panel.mX + kCardW, 0.f));
                const float rowH = kRowH * scale;
                row.y = std::floor(y);
                row.w = row.y + rowH;
                if (row.w < body.y) { y += rowH; continue; }
                if (row.y > body.w) break;

                const bool hovered = mouseIn(row) && gDraggingPanel < 0;
                const bool on = mod->mEnabled;

                float& sw = gSwitch[mod->mName];
                sw = approach(sw, on ? 1.f : 0.f, 16.f);
                float& ex = gExpand[mod->mName];
                ex = approach(ex, mod->showSettings ? 1.f : 0.f, 16.f);

                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w),
                                  Theme::alpha(hovered ? kRowHover : kRow, anim), last && ex < 0.01f ? kRadius : 0.f,
                                  last && ex < 0.01f ? ImDrawFlags_RoundCornersBottom : 0);

                Theme::text(dl, f, kTextSize, ImVec2(row.x + 12.f, row.y + kRowH * 0.5f * scale - 9.f),
                            Theme::alpha(on ? kText : kTextDim, anim), mod->mName);

                // the keybind sits before the switch
                if (ClickGui::gSettings.mShowBinds && mod->mKey != 0)
                {
                    const std::string bind = keyName(mod->mKey);
                    const ImVec2 size = Theme::textSize(f, kSmallText, bind);
                    const float swLeft = row.z - 12.f - (kRowH - 12.f) * 1.8f;
                    Theme::text(dl, f, kSmallText, ImVec2(swLeft - 8.f - size.x, row.y + kRowH * 0.5f * scale - 8.f),
                                Theme::alpha(kTextFaint, anim), bind);
                }

                drawSwitch(dl, ImVec4(row.z - 12.f - (kRowH - 12.f) * 1.8f, row.y + 6.f * scale,
                                      row.z - 12.f, row.w - 6.f * scale),
                           sw, anim);

                if (hovered)
                {
                    if (!mod->mDescription.empty()) gTooltip = mod->mDescription;

                    if (ImGui::IsMouseClicked(0) && !gBindModule && !gEditingText)
                    {
                        mod->toggle();
                        safeGame([]() {
                            if (auto* ci = ClientInstance::get())
                                ci->playUi("random.click", 0.6f, 1.4f);
                        });
                    }
                    if (ImGui::IsMouseClicked(1))
                    {
                        mod->showSettings = !mod->showSettings;
                        safeGame([]() {
                            if (auto* ci = ClientInstance::get()) ci->playUi("random.pop", 0.5f, 1.2f);
                        });
                    }
                    if (ImGui::IsMouseClicked(2)) gBindModule = mod.get();
                }

                y += rowH;

                // ------------------------------------------------- settings
                if (ex > 0.01f)
                {
                    for (size_t si = 0; si < mod->mSettings.size(); ++si)
                    {
                        Setting* s = mod->mSettings[si];
                        if (!s || !s->mIsVisible()) continue;

                        ImVec4 srow = scaled(ImVec4(panel.mX, 0.f, panel.mX + kCardW, 0.f));
                        srow.y = std::floor(y);
                        srow.w = srow.y + rowH;
                        y += rowH;

                        if (srow.w < body.y) continue;
                        if (srow.y > body.w) break;

                        const bool sHover = mouseIn(srow) && gDraggingPanel < 0;
                        dl->AddRectFilled(ImVec2(srow.x, srow.y), ImVec2(srow.z, srow.w),
                                          Theme::alpha(sHover ? IM_COL32(36, 36, 36, 255) : kSettingRow, anim));

                        const float labelY = srow.y + kRowH * 0.5f * scale - 8.f;
                        Theme::text(dl, f, kSmallText, ImVec2(srow.x + 20.f, labelY),
                                    Theme::alpha(sHover ? kText : kTextDim, anim), s->mName);

                        switch (s->mType)
                        {
                        case SettingType::Bool:
                        {
                            auto* b = reinterpret_cast<BoolSetting*>(s);
                            float& t = gSwitch[mod->mName + "." + s->mName];
                            t = approach(t, b->mValue ? 1.f : 0.f, 18.f);
                            if (sHover && ImGui::IsMouseClicked(0)) b->mValue = !b->mValue;
                            drawSwitch(dl, ImVec4(srow.z - 12.f - (kRowH - 14.f) * 1.8f, srow.y + 8.f * scale,
                                                  srow.z - 12.f, srow.w - 8.f * scale),
                                       t, anim);
                            break;
                        }
                        case SettingType::Number:
                        {
                            auto* n = reinterpret_cast<NumberSetting*>(s);
                            const float range = n->mMax - n->mMin;
                            const float t = range <= 0.f ? 0.f : std::clamp((n->mValue - n->mMin) / range, 0.f, 1.f);

                            char buf[32];
                            snprintf(buf, sizeof(buf), "%.2f", n->mValue);
                            std::string v(buf);
                            while (v.size() > 2 && v.back() == '0') v.pop_back();
                            if (!v.empty() && v.back() == '.') v.pop_back();

                            const ImVec4 track(srow.x + 20.f, srow.y + kRowH * scale - 10.f, srow.z - 20.f,
                                               srow.y + kRowH * scale - 4.f);
                            drawSlider(dl, track, t, sHover, anim);

                            const ImVec2 vs = Theme::textSize(f, kSmallText, v);
                            Theme::text(dl, f, kSmallText, ImVec2(srow.z - 14.f - vs.x, labelY),
                                        Theme::alpha(kTextFaint, anim), v);

                            if (sHover && ImGui::IsMouseDown(0) && gDraggingPanel < 0)
                            {
                                const float nt = std::clamp((mouse.x - track.x) / std::max(1.f, track.z - track.x), 0.f, 1.f);
                                float nv = n->mMin + range * nt;
                                if (n->mStep > 0.f) nv = std::round(nv / n->mStep) * n->mStep;
                                n->mValue = std::clamp(nv, n->mMin, n->mMax);
                            }
                            // middle click snaps the value to the configured step
                            if (sHover && ImGui::IsMouseClicked(2) && midclickRounding > 0.f)
                                n->mValue = std::clamp(std::round(n->mValue / midclickRounding) * midclickRounding,
                                                       n->mMin, n->mMax);
                            break;
                        }
                        case SettingType::Enum:
                        {
                            auto* e = reinterpret_cast<EnumSetting*>(s);
                            const int idx = e->mValues.empty() ? -1 : std::clamp(e->mValue, 0, static_cast<int>(e->mValues.size()) - 1);
                            const std::string current = idx >= 0 ? e->mValues[idx] : "?";
                            const ImVec2 cs = Theme::textSize(f, kSmallText, current);
                            Theme::text(dl, f, kSmallText, ImVec2(srow.z - 16.f - cs.x, labelY),
                                        Theme::alpha(kTextFaint, anim), current);

                            if (sHover && ImGui::IsMouseClicked(0))
                            {
                                s->enumExtended = !s->enumExtended;
                                s->enumSlide = s->enumExtended ? 1.f : 0.f;
                            }

                            if (s->enumExtended && s->enumSlide > 0.01f)
                            {
                                for (int vi = 0; vi < static_cast<int>(e->mValues.size()); ++vi)
                                {
                                    ImVec4 orow = scaled(ImVec4(panel.mX, 0.f, panel.mX + kCardW, 0.f));
                                    orow.y = std::floor(y);
                                    orow.w = orow.y + rowH;
                                    y += rowH;
                                    if (orow.y > body.w) break;

                                    const bool oHover = mouseIn(orow) && gDraggingPanel < 0;
                                    const bool selected = e->mValue == vi;
                                    dl->AddRectFilled(ImVec2(orow.x, orow.y), ImVec2(orow.z, orow.w),
                                                      Theme::alpha(oHover ? IM_COL32(38, 38, 38, 255) : IM_COL32(24, 24, 24, 255), anim));
                                    Theme::text(dl, f, kSmallText, ImVec2(orow.x + 32.f, orow.y + kRowH * 0.5f * scale - 8.f),
                                                Theme::alpha(selected ? Theme::ColAccent : (oHover ? kText : kTextFaint), anim),
                                                e->mValues[vi]);
                                    if (oHover && ImGui::IsMouseClicked(0))
                                    {
                                        e->mValue = vi;
                                        s->enumExtended = false;
                                        s->enumSlide = 0.f;
                                    }
                                }
                            }
                            break;
                        }
                        case SettingType::Color:
                        {
                            auto* c = reinterpret_cast<ColorSetting*>(s);
                            const ImVec4 swatch(srow.z - 40.f, srow.y + 7.f, srow.z - 16.f, srow.w - 7.f);
                            dl->AddRectFilled(ImVec2(swatch.x, swatch.y), ImVec2(swatch.z, swatch.w),
                                              IM_COL32(static_cast<int>(c->mValue[0] * 255), static_cast<int>(c->mValue[1] * 255),
                                                       static_cast<int>(c->mValue[2] * 255), static_cast<int>(c->mValue[3] * 255)),
                                              3.f);
                            dl->AddRect(ImVec2(swatch.x, swatch.y), ImVec2(swatch.z, swatch.w), Theme::alpha(kTextFaint, anim), 3.f);
                            break;
                        }
                        case SettingType::String:
                        {
                            auto* str = reinterpret_cast<StringSetting*>(s);
                            const bool editing = gEditingText == s;
                            const std::string shown = editing ? gEditBuffer : str->mValue;
                            const ImVec4 field(srow.x + 100.f, srow.y + 6.f * scale, srow.z - 14.f, srow.w - 6.f * scale);
                            dl->AddRectFilled(ImVec2(field.x, field.y), ImVec2(field.z, field.w),
                                              Theme::alpha(IM_COL32(16, 16, 16, 255), anim), 3.f);
                            if (editing)
                                dl->AddRect(ImVec2(field.x, field.y), ImVec2(field.z, field.w), Theme::alpha(Theme::ColAccent, anim), 3.f);
                            Theme::text(dl, f, kSmallText, ImVec2(field.x + 5.f, field.y + 3.f),
                                        Theme::alpha(shown.empty() ? kTextFaint : kText, anim), shown.empty() ? "<empty>" : shown);
                            if (sHover && ImGui::IsMouseClicked(0) && !editing)
                            {
                                gEditingText = s;
                                gEditBuffer = str->mValue;
                            }
                            break;
                        }
                        default: break;
                        }
                    }
                }
            }
            dl->PopClipRect();
        }

        // the drag of a panel must not block the scroll of another
        if (ImGui::IsMouseReleased(0)) gDraggingPanel = -1;

        // ------------------------------------------------------------ tooltip
        if (ClickGui::gSettings.mTooltips && !gTooltip.empty() && gTooltip != gLastTooltip)
        {
            gLastTooltip = gTooltip;
            const auto now = std::chrono::steady_clock::now();
            if (gTooltipPushed.time_since_epoch().count() == 0 ||
                std::chrono::duration_cast<std::chrono::milliseconds>(now - gTooltipPushed).count() > 250)
            {
                Notifier::push(gTooltip, Notification::Type::Info, 2.2f);
                gTooltipPushed = now;
            }
        }
        if (ClickGui::gSettings.mTooltips && !gTooltip.empty())
        {
            const ImVec2 size = Theme::textSize(f, kSmallText, gTooltip);
            const ImVec4 box(8.f, screen.y - 30.f, 8.f + size.x + 16.f, screen.y - 8.f);
            dl->AddRectFilled(ImVec2(box.x, box.y), ImVec2(box.z, box.w), IM_COL32(18, 18, 18, static_cast<int>(240 * anim)), 6.f);
            Theme::text(dl, f, kSmallText, ImVec2(box.x + 8.f, box.y + 5.f), Theme::alpha(kTextDim, anim), gTooltip);
        }

        // ------------------------------------------------------- bind overlay
        if (gBindModule)
        {
            const ImVec4 popup(screen.x * 0.5f - 150.f, screen.y * 0.5f - 46.f, screen.x * 0.5f + 150.f,
                               screen.y * 0.5f + 46.f);
            dl->AddRectFilled(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), IM_COL32(20, 20, 20, 250), 12.f);
            dl->AddRect(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), IM_COL32(48, 48, 48, 255), 12.f);
            Theme::text(dl, f, 15.f, ImVec2(popup.x + 16.f, popup.y + 14.f), kText, "Bind module");
            Theme::text(dl, f, kSmallText, ImVec2(popup.x + 16.f, popup.y + 38.f), kTextDim,
                        "Press a key. ESC or DEL clears it.");
            Theme::text(dl, f, kSmallText, ImVec2(popup.x + 16.f, popup.y + 58.f), kTextFaint,
                        gBindModule->mName + "  (" + keyName(gBindModule->mKey) + ")");
        }
    }
} // namespace ModernGui
