//
// ClickGui.cpp - the in-game menu, laid out like Horion's click gui.
//
// The whole thing is hand drawn on the ImGui background draw list (no widgets),
// so it renders on top of the game with the same crisp text the rest of the
// client uses. Every frame does three things:
//
//   1. update the open/close animation and the tab + row hover animations
//   2. work out the geometry of the window (always clamped inside the screen)
//   3. draw it, then handle clicks
//
// Clicks are resolved after drawing so the rows that were drawn this frame are
// the rows that react, which matters while the window is animating.
//

#include <imgui_internal.h>
#include "ClickGui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include <build_info.h>

#include <Features/FeatureManager.hpp>
#include <Features/GUI/ModernDropdown.hpp>
#include <Features/GUI/Theme.hpp>
#include <Features/Modules/Module.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <Features/Modules/Setting.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

namespace ClickGui
{
    Settings gSettings{};

    namespace
    {
        // ------------------------------------------------------------- state
        bool gOpen = false;
        float gAnim = 0.f; // 0 closed .. 1 open

        int gCategory = 0;
        int gBindingModule = -1; // index into the module list

        bool gDragging = false;
        ImVec2 gDragStart{};
        ImVec2 gWindowStart{};
        ImVec2 gWindowPos{};
        bool gHasPosition = false;

        bool gMenuKeyHeld = false;  // key auto-repeat must not spam the toggle
        bool gOpenSelfPending = false; // open requested before the ui was ready
        // Whether the game had the mouse when the menu opened. If it did not
        // (chat, inventory, a pause screen) the menu must not grab it on close,
        // otherwise closing the menu steals the cursor from that screen.
        bool gHadMouse = false;
        int gScroll = 0; // one frame of wheel input, consumed by the dropdown

        bool gEditingText = false;
        std::string gEditBuffer;
        Setting* gEditingSetting = nullptr;

        std::map<std::string, float> gRowAnim;    // per row hover
        std::map<std::string, float> gExpandAnim; // per module settings height

        // Horion's gui is compact: 12px rows, 1px padding, flat colours.
        constexpr float kRowH = 20.f;
        constexpr float kTabW = 112.f;
        constexpr float kPad = 8.f;
        constexpr float kTitleH = 28.f;
        constexpr float kTextSize = 15.f;
        constexpr float kSmallText = 13.f;

        // ------------------------------------------------------------ palette
        // Deliberately flat, like Horion: one dark background, slightly lighter
        // rows, and the accent only for the enabled state.
        inline constexpr ImU32 kBackground = IM_COL32(12, 12, 12, 255);
        inline constexpr ImU32 kTabStrip = IM_COL32(8, 8, 8, 255);
        inline constexpr ImU32 kRow = IM_COL32(24, 24, 24, 255);
        inline constexpr ImU32 kRowAlt = IM_COL32(20, 20, 20, 255);
        inline constexpr ImU32 kRowHover = IM_COL32(36, 36, 36, 255);
        inline constexpr ImU32 kRowOn = IM_COL32(30, 30, 30, 255);
        inline constexpr ImU32 kBorder = IM_COL32(48, 48, 48, 255);
        inline constexpr ImU32 kText = IM_COL32(232, 232, 232, 255);
        inline constexpr ImU32 kTextDim = IM_COL32(160, 160, 160, 255);
        inline constexpr ImU32 kTextFaint = IM_COL32(110, 110, 110, 255);
        inline constexpr ImU32 kAccent = IM_COL32(124, 92, 255, 255);
        inline constexpr ImU32 kOn = IM_COL32(85, 200, 130, 255);

        // -------------------------------------------------------------- safety
        // Every entry point here is reached from the window procedure, before
        // the game has finished booting. ClientInstance itself is cached in a
        // static, so it can be non-null while its members are not ready yet.
        // Nothing in this file may touch the game without going through this,
        // and every use is wrapped in a try/catch so a bad pointer inside the
        // sdk reports itself in the console instead of ending the process with
        // an access violation and no information.
        ClientInstance* game()
        {
            __try
            {
                ClientInstance* ci = ClientInstance::get();
                if (ci && ci->getGuiData()) return ci;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return nullptr;
            }
            return nullptr;
        }

        template <typename F>
        void safe(const char* what, F&& fn)
        {
            __try
            {
                fn();
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                spdlog::error("[ClickGui] {} raised an access violation", what);
            }
        }

        // ------------------------------------------------------------ helpers
        ImVec2 screenSize()
        {
            if (ClientInstance* ci = game())
                if (auto* gui = ci->getGuiData())
                    return ImVec2(gui->mResolution.x, gui->mResolution.y);
            return ImGui::GetIO().DisplaySize;
        }

        float frameTime() { return ImGui::GetIO().DeltaTime; }

        bool mouseIn(const ImVec4& r)
        {
            const ImVec2 p = ImGui::GetIO().MousePos;
            return p.x >= r.x && p.y >= r.y && p.x <= r.z && p.y <= r.w;
        }

        std::string toLower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        std::string keyName(int vk)
        {
            if (vk == 0 || vk == -1) return "none";
            switch (vk)
            {
            case VK_LBUTTON: return "LMB";
            case VK_RBUTTON: return "RMB";
            case VK_MBUTTON: return "MMB";
            case VK_SHIFT: case VK_LSHIFT: return "SHIFT";
            case VK_CONTROL: case VK_LCONTROL: return "CTRL";
            case VK_MENU: case VK_LMENU: return "ALT";
            case VK_SPACE: return "SPACE";
            case VK_TAB: return "TAB";
            case VK_RETURN: return "ENTER";
            case VK_ESCAPE: return "ESC";
            case VK_INSERT: return "INS";
            case VK_DELETE: return "DEL";
            case VK_HOME: return "HOME";
            case VK_END: return "END";
            case VK_UP: return "UP";
            case VK_DOWN: return "DOWN";
            case VK_LEFT: return "LEFT";
            case VK_RIGHT: return "RIGHT";
            default: break;
            }
            if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
            if (vk >= '0' && vk <= '9') return std::string(1, static_cast<char>(vk));
            if (vk >= 'A' && vk <= 'Z') return std::string(1, static_cast<char>(vk));
            return "K" + std::to_string(vk);
        }

        ModuleManager* moduleManager()
        {
            if (!gFeatureManager || !gFeatureManager->mModuleManager) return nullptr;
            return gFeatureManager->mModuleManager.get();
        }

        int moduleIndex(Module* mod)
        {
            auto* mm = moduleManager();
            if (!mm || !mod) return -1;
            auto& list = mm->getModules();
            for (int i = 0; i < static_cast<int>(list.size()); ++i)
                if (list[i].get() == mod) return i;
            return -1;
        }

        std::vector<std::shared_ptr<Module>> categoryModules()
        {
            std::vector<std::shared_ptr<Module>> out;
            auto* mm = moduleManager();
            if (!mm) return out;
            for (auto& mod : mm->getModules())
            {
                if (!mod || mod->mHidden) continue;
                if (static_cast<int>(mod->mCategory) != gCategory) continue;
                out.push_back(mod);
            }
            return out;
        }

        ImFont* pickFont(bool bold)
        {
            ImFont* f = FontHelper::getFont(false, bold, true);
            if (!f) f = FontHelper::getFont(false, bold, false);
            if (!f) f = ImGui::GetFont();
            if (f) ImGui::SetCurrentFont(f);
            return f;
        }

        float settingsHeight(const Module* mod)
        {
            if (!mod->showSettings) return 0.f;
            float h = 0.f;
            for (const auto* s : mod->mSettings)
            {
                if (!s) continue;
                h += kRowH;
                if (s->mType == SettingType::Enum && s->enumExtended)
                    h += kRowH * static_cast<float>(reinterpret_cast<const EnumSetting*>(s)->mValues.size());
            }
            return h;
        }

        // -------------------------------------------------------------- input
        // The key that opens the menu, as reference for "no bind".
        bool isMenuKey(int vk) { return vk == gSettings.mKey; }

        // ------------------------------------------------------------- drawing
        void drawCross(ImDrawList* dl, ImVec2 center, float size, ImU32 col, bool plus)
        {
            // Horion marks "has settings" with a plus and "open" with a minus
            dl->AddLine(ImVec2(center.x - size, center.y), ImVec2(center.x + size, center.y), col, 1.4f);
            if (plus) dl->AddLine(ImVec2(center.x, center.y - size), ImVec2(center.x, center.y + size), col, 1.4f);
        }

        void drawCheckbox(ImDrawList* dl, const ImVec4& box, bool on, bool hovered)
        {
            dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), hovered ? kText : kTextDim, 1.f);
            if (!on) return;
            const ImVec4 inner(box.x + 2.f, box.y + 2.f, box.z - 2.f, box.w - 2.f);
            dl->AddRectFilled(ImVec2(inner.x, inner.y), ImVec2(inner.z, inner.w), kAccent, 1.f);
        }

        // Returns the height used, so the caller can advance the cursor.
        float drawSetting(ImDrawList* dl, ImFont* font, Module* mod, Setting* setting, float x, float y, float w)
        {
            const ImVec4 row(x, y, x + w, y + kRowH);
            const bool hovered = mouseIn(row);
            const std::string id = mod->mName + "." + setting->mName;
            ImGui::PushID(setting->mName.c_str());

            switch (setting->mType)
            {
            case SettingType::Bool:
            {
                auto* b = reinterpret_cast<BoolSetting*>(setting);
                const ImVec4 box(x + w - kRowH + 4.f, y + 3.f, x + w - 8.f, y + kRowH - 3.f);
                if (hovered && ImGui::IsMouseClicked(0)) b->mValue = !b->mValue;
                Theme::text(dl, font, kSmallText, ImVec2(x + 18.f, y + 2.f), hovered ? kText : kTextDim, setting->mName);
                drawCheckbox(dl, box, b->mValue, hovered);
                break;
            }
            case SettingType::Number:
            {
                auto* n = reinterpret_cast<NumberSetting*>(setting);
                const float range = n->mMax - n->mMin;
                const float t = range <= 0.f ? 0.f : std::clamp((n->mValue - n->mMin) / range, 0.f, 1.f);

                Theme::text(dl, font, kSmallText, ImVec2(x + 18.f, y + 2.f), hovered ? kText : kTextDim, setting->mName);

                // value on the right, Horion prints it in brackets
                char value[32];
                snprintf(value, sizeof(value), "%.2f", n->mValue);
                std::string vs(value);
                while (vs.size() > 2 && vs.back() == '0') vs.pop_back();
                if (!vs.empty() && vs.back() == '.') vs.pop_back();
                const ImVec2 vsize = Theme::textSize(font, kSmallText, vs);
                Theme::text(dl, font, kSmallText, ImVec2(x + w - 8.f - vsize.x, y + 2.f), kTextFaint, vs);

                const ImVec4 track(x + 18.f, y + kRowH - 6.f, x + w - 8.f, y + kRowH - 3.f);
                dl->AddRectFilled(ImVec2(track.x, track.y), ImVec2(track.z, track.w), IM_COL32(40, 40, 40, 255), 1.f);
                dl->AddRectFilled(ImVec2(track.x, track.y), ImVec2(track.x + (track.z - track.x) * t, track.w), kAccent, 1.f);

                if (hovered && ImGui::IsMouseDown(0) && !gDragging)
                {
                    const float nt = std::clamp((ImGui::GetIO().MousePos.x - track.x) / std::max(1.f, track.z - track.x), 0.f, 1.f);
                    float nv = n->mMin + range * nt;
                    if (n->mStep > 0.f) nv = std::round(nv / n->mStep) * n->mStep;
                    n->mValue = std::clamp(nv, n->mMin, n->mMax);
                }
                break;
            }
            case SettingType::Enum:
            {
                auto* e = reinterpret_cast<EnumSetting*>(setting);
                const int idx = e->mValues.empty() ? -1 : std::clamp(e->mValue, 0, static_cast<int>(e->mValues.size()) - 1);
                const std::string current = idx >= 0 ? e->mValues[idx] : "?";

                Theme::text(dl, font, kSmallText, ImVec2(x + 18.f, y + 2.f), hovered ? kText : kTextDim, setting->mName);
                const ImVec2 csize = Theme::textSize(font, kSmallText, current);
                Theme::text(dl, font, kSmallText, ImVec2(x + w - 26.f - csize.x, y + 2.f), kTextFaint, current);
                drawCross(dl, ImVec2(x + w - 12.f, y + kRowH * 0.5f), 4.f, hovered ? kText : kTextDim,
                          !setting->enumExtended);

                if (hovered && ImGui::IsMouseClicked(0)) setting->enumExtended = !setting->enumExtended;

                float used = kRowH;
                if (setting->enumExtended)
                {
                    for (int i = 0; i < static_cast<int>(e->mValues.size()); ++i)
                    {
                        const ImVec4 opt(x + 14.f, y + used, x + w, y + used + kRowH);
                        const bool sel = e->mValue == i;
                        const bool oHover = mouseIn(opt);
                        if (sel || oHover)
                            dl->AddRectFilled(ImVec2(opt.x - 4.f, opt.y), ImVec2(opt.z, opt.w), oHover ? kRowHover : kRowOn, 0.f);
                        Theme::text(dl, font, kSmallText, ImVec2(opt.x + 10.f, opt.y + 2.f), sel ? kAccent : (oHover ? kText : kTextFaint),
                                    e->mValues[i]);
                        if (oHover && ImGui::IsMouseClicked(0))
                        {
                            e->mValue = i;
                            setting->enumExtended = false;
                        }
                        used += kRowH;
                    }
                }
                ImGui::PopID();
                return used;
            }
            case SettingType::Color:
            {
                auto* c = reinterpret_cast<ColorSetting*>(setting);
                Theme::text(dl, font, kSmallText, ImVec2(x + 18.f, y + 2.f), hovered ? kText : kTextDim, setting->mName);
                const ImVec4 sw(x + w - 34.f, y + 3.f, x + w - 10.f, y + kRowH - 3.f);
                dl->AddRectFilled(ImVec2(sw.x, sw.y), ImVec2(sw.z, sw.w),
                                  IM_COL32(static_cast<int>(c->mValue[0] * 255.f), static_cast<int>(c->mValue[1] * 255.f),
                                           static_cast<int>(c->mValue[2] * 255.f), static_cast<int>(c->mValue[3] * 255.f)));
                dl->AddRect(ImVec2(sw.x, sw.y), ImVec2(sw.z, sw.w), kBorder);
                break;
            }
            case SettingType::String:
            {
                auto* str = reinterpret_cast<StringSetting*>(setting);
                Theme::text(dl, font, kSmallText, ImVec2(x + 18.f, y + 2.f), hovered ? kText : kTextDim, setting->mName);

                const ImVec4 field(x + 14.f, y + 2.f, x + w - 6.f, y + kRowH - 2.f);
                const bool editing = gEditingSetting == setting && gEditingText;
                dl->AddRectFilled(ImVec2(field.x, field.y), ImVec2(field.z, field.w), IM_COL32(16, 16, 16, 255), 1.f);
                dl->AddRect(ImVec2(field.x, field.y), ImVec2(field.z, field.w), editing ? kAccent : kBorder, 1.f);

                // the name is drawn inside the field while it is empty
                const std::string shown = editing ? gEditBuffer : str->mValue;
                if (shown.empty() && !editing)
                    Theme::text(dl, font, kSmallText, ImVec2(field.x + 4.f, field.y + 1.f), kTextFaint, "<empty>");
                else
                    Theme::text(dl, font, kSmallText, ImVec2(field.x + 4.f, field.y + 1.f), kText, shown);

                if (editing && std::fmod(ImGui::GetTime(), 1.f) < 0.55f)
                {
                    const float cx = field.x + 4.f + Theme::textSize(font, kSmallText, shown).x + 1.f;
                    dl->AddLine(ImVec2(cx, field.y + 2.f), ImVec2(cx, field.w - 2.f), kText);
                }

                if (hovered && ImGui::IsMouseClicked(0) && !editing)
                {
                    gEditingText = true;
                    gEditingSetting = setting;
                    gEditBuffer = str->mValue;
                }
                break;
            }
            }
            ImGui::PopID();
            return kRowH;
        }

        // Draws one module row (and its settings). Returns the total height.
        float drawModule(ImDrawList* dl, ImFont* font, ImFont* bold, Module* mod, float x, float y, float w,
                         bool lastInList)
        {
            const ImVec4 row(x, y, x + w, y + kRowH);
            const bool hovered = mouseIn(row) && !gDragging;
            const bool on = mod->mWantedState;

            float& hover = gRowAnim[mod->mName];
            hover = Theme::approach(hover, hovered ? 1.f : 0.f, 24.f, frameTime());

            dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w),
                              hover > 0.5f ? kRowHover : (on ? kRowOn : (lastInList ? kRow : kRowAlt)));

            if (on)
                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.x + 2.f, row.w), kAccent);

            Theme::text(dl, font, kTextSize, ImVec2(row.x + 10.f, row.y + 2.f), on ? kText : kTextDim, mod->mName);

            // keybind hint on the right, dim, like Horion's "[key]" column
            if (gSettings.mShowBinds && mod->mKey != 0)
            {
                const std::string bind = "[" + keyName(mod->mKey) + "]";
                const ImVec2 size = Theme::textSize(font, kSmallText, bind);
                Theme::text(dl, font, kSmallText, ImVec2(row.z - size.x - 22.f, row.y + 3.f), kTextFaint, bind);
            }

            // the plus / minus toggle for the settings, Horion puts it far right
            const ImVec2 cross(row.z - 11.f, row.y + kRowH * 0.5f);
            drawCross(dl, cross, 4.5f, hovered ? kText : kTextDim, !mod->showSettings);

            // tooltip at the bottom of the screen, like Horion
            if (hovered && gSettings.mTooltips && !mod->mDescription.empty())
            {
                const ImVec2 screen = screenSize();
                const std::string tip = mod->mDescription;
                const ImVec2 size = Theme::textSize(font, kSmallText, tip);
                const ImVec4 box(6.f, screen.y - 22.f, 6.f + size.x + 10.f, screen.y - 6.f);
                dl->AddRectFilled(ImVec2(box.x, box.y), ImVec2(box.z, box.w), kBackground);
                dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), kBorder);
                Theme::text(dl, font, kSmallText, ImVec2(box.x + 5.f, box.y + 2.f), kTextDim, tip);
            }

            float total = kRowH;

            // settings panel
            float& expand = gExpandAnim[mod->mName];
            expand = Theme::approach(expand, settingsHeight(mod), 22.f, frameTime());
            if (expand > 0.5f)
            {
                dl->AddRectFilled(ImVec2(row.x, row.w), ImVec2(row.z, row.w + expand), IM_COL32(14, 14, 14, 255));
                dl->PushClipRect(ImVec2(row.x, row.w), ImVec2(row.z, row.w + expand), true);

                float sy = row.w;
                for (auto* s : mod->mSettings)
                {
                    if (!s) continue;
                    sy += drawSetting(dl, font, mod, s, row.x, sy, w);
                }
                dl->PopClipRect();
                total += expand;
            }

            return total;
        }

        // The left tab strip: one entry per category, the active one highlighted.
        void drawTabs(ImDrawList* dl, ImFont* font, ImFont* bold, const ImVec4& strip)
        {
            const ImVec2 mouse = ImGui::GetIO().MousePos;

            // brand mark at the top, same place Horion puts its logo
            dl->AddRectFilled(ImVec2(strip.x, strip.y), ImVec2(strip.x + 3.f, strip.y + kTitleH), kAccent);
            Theme::text(dl, bold, 16.f, ImVec2(strip.x + 11.f, strip.y + 4.f), kText, "AuraLB");

            float y = strip.y + kTitleH + 6.f;
            for (int i = 0; i < static_cast<int>(ModuleCategoryNames.size()); ++i)
            {
                const ImVec4 item(strip.x, y, strip.z, y + kRowH + 5.f);
                const bool hovered = mouseIn(item) && !gDragging;
                if (i == gCategory)
                    dl->AddRectFilled(ImVec2(item.x, item.y), ImVec2(item.z, item.w), kRowOn);
                else if (hovered)
                    dl->AddRectFilled(ImVec2(item.x, item.y), ImVec2(item.z, item.w), IM_COL32(20, 20, 20, 255));

                if (i == gCategory) dl->AddRectFilled(ImVec2(item.x, item.y), ImVec2(item.x + 2.f, item.w), kAccent);

                Theme::text(dl, i == gCategory ? bold : font, kTextSize, ImVec2(item.x + 13.f, item.y + 2.5f),
                            i == gCategory ? kText : (hovered ? kTextDim : kTextFaint), ModuleCategoryNames[i]);

                if (hovered && ImGui::IsMouseClicked(0))
                {
                    gCategory = i;
                    gEditingText = false;
                    gEditingSetting = nullptr;
                }
                y += kRowH + 5.f;
            }

            // footer: version and the key that closes the menu
            const float fy = strip.w - 36.f;
            Theme::text(dl, font, kSmallText, ImVec2(strip.x + 10.f, fy), kTextFaint, std::string("v") + AURALB_VERSION);
            Theme::text(dl, font, kSmallText, ImVec2(strip.x + 11.f, fy + 15.f), kTextFaint,
                        keyName(gSettings.mKey) + " to close");
        }

        void drawBindPopup(ImDrawList* dl, ImFont* font, ImFont* bold)
        {
            const ImVec2 screen = screenSize();
            const ImVec4 popup(screen.x * 0.5f - 140.f, screen.y * 0.5f - 44.f, screen.x * 0.5f + 140.f,
                               screen.y * 0.5f + 44.f);
            dl->AddShadowRect(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), IM_COL32(0, 0, 0, 170), 40.f,
                              ImVec2(0, 6.f), 0, 0.f);
            dl->AddRectFilled(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), kBackground);
            dl->AddRect(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), kBorder);

            auto* mm = moduleManager();
            const bool valid = mm && gBindingModule >= 0 && gBindingModule < static_cast<int>(mm->getModules().size());
            const std::string name = valid ? mm->getModules()[gBindingModule]->mName : "module";
            const std::string current = valid ? keyName(mm->getModules()[gBindingModule]->mKey) : "none";

            Theme::text(dl, bold, 16.f, ImVec2(popup.x + 16.f, popup.y + 12.f), kText, "Bind " + name);
            Theme::text(dl, font, kSmallText, ImVec2(popup.x + 16.f, popup.y + 36.f), kTextDim,
                        "Press a key. ESC or DEL clears it.");
            Theme::text(dl, font, kSmallText, ImVec2(popup.x + 16.f, popup.y + 56.f), kTextFaint, "now: " + current);
            dl->AddRectFilled(ImVec2(popup.x + 14.f, popup.w - 8.f), ImVec2(popup.x + 74.f, popup.w - 6.f), kAccent);
        }
    } // namespace

    // -------------------------------------------------------------- lifecycle
    void init()
    {
        gOpen = false;
        gAnim = 0.f;
        gCategory = 0;
        gBindingModule = -1;
        gMenuKeyHeld = false;
        gDragging = false;
        gHasPosition = false;
        gEditingText = false;
        gEditingSetting = nullptr;
        gEditBuffer.clear();
        gRowAnim.clear();
        gExpandAnim.clear();
        ModernGui::init();
    }

    void shutdown()
    {
        if (gOpen) setOpen(false);
        gRowAnim.clear();
        gExpandAnim.clear();
        ModernGui::shutdown();
    }

    bool isOpen() { return gOpen; }
    bool isBindingKey() { return gBindingModule >= 0; }

    void setOpen(bool open)
    {
        if (open == gOpen) return;
        gOpen = open;
        safe("setOpen", [open]() {
            if (ClientInstance* ci = game())
            {
                if (open)
                {
                    // the cursor is released every frame below as well, the game
                    // re-grabs it whenever a screen changes
                    gHadMouse = ci->getMouseGrabbed();
                    ci->setDisableInput(true);
                    ci->releaseMouse();
                }
                else
                {
                    ci->setDisableInput(false);
                    if (gHadMouse) ci->grabMouse();
                }
            }
        });
        if (!open)
        {
            gBindingModule = -1;
            gEditingText = false;
            gEditingSetting = nullptr;
            ModernGui::cancelBinding();
        }
        ImGui::GetIO().MouseDrawCursor = open;
    }

    void toggle() { setOpen(!gOpen); }

    // ------------------------------------------------------------------ input
    void onKey(int vk, bool down)
    {
        if (vk == 0) return;

        // The dropdown style owns its own rows, binds and text input, so while
        // it is active any key that is not the menu toggle belongs to it.
        if (gSettings.mStyle == Style::Dropdown)
        {
            if (vk != gSettings.mKey)
            {
                if (gOpen || ModernGui::isBinding())
                {
                    if (ModernGui::onKey(vk, down)) return;
                    if (gOpen && down && vk == VK_ESCAPE) setOpen(false);
                }
                return;
            }

            // A bind in progress swallows the menu key, otherwise the menu closes
            // while the user is still choosing a key.
            if (ModernGui::isBinding())
            {
                ModernGui::onKey(vk, down);
                return;
            }
        }

        // text input for a StringSetting row takes priority over everything
        if (gEditingText && gEditingSetting)
        {
            if (!down) return;
            if (vk == VK_RETURN || vk == VK_ESCAPE)
            {
                gEditingText = false;
                gEditingSetting = nullptr;
                return;
            }
            if (vk == VK_BACK)
            {
                if (!gEditBuffer.empty()) gEditBuffer.pop_back();
                if (auto* str = dynamic_cast<StringSetting*>(gEditingSetting)) str->mValue = gEditBuffer;
                return;
            }
            if (vk == VK_SPACE)
            {
                if (gEditBuffer.size() < 96) gEditBuffer.push_back(' ');
                if (auto* str = dynamic_cast<StringSetting*>(gEditingSetting)) str->mValue = gEditBuffer;
                return;
            }
            if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
            {
                if (gEditBuffer.size() < 96) gEditBuffer.push_back(static_cast<char>(vk));
                if (auto* str = dynamic_cast<StringSetting*>(gEditingSetting)) str->mValue = gEditBuffer;
                return;
            }
            return;
        }

        // a bind is waiting for a key
        if (gBindingModule >= 0)
        {
            if (!down) return;
            auto* mm = moduleManager();
            if (mm && gBindingModule < static_cast<int>(mm->getModules().size()))
            {
                auto& mod = mm->getModules()[gBindingModule];
                if (mod)
                {
                    if (vk == VK_ESCAPE || vk == VK_DELETE || vk == VK_BACK) mod->mKey = 0;
                    else if (!isMenuKey(vk)) mod->mKey = vk;
                }
            }
            gBindingModule = -1;
            return;
        }

        // The window procedure sends a key down every time the key repeats, so
        // the toggle key is edge triggered instead of level triggered.
        if (vk == gSettings.mKey)
        {
            if (down && !gMenuKeyHeld)
            {
                // The window procedure runs before the present hook has ever
                // drawn a frame on a fresh injection, and setOpen() needs the
                // gui resolution, so the first press only schedules the open.
                if (ImGui::GetCurrentContext() && ImGui::GetIO().DisplaySize.x > 0.f) toggle();
                else gOpenSelfPending = gOpen = true;
            }
            gMenuKeyHeld = down;
            return;
        }
        gMenuKeyHeld = false;

        if (!down) return;

        if (!gOpen) return;

        if (vk == VK_ESCAPE)
        {
            setOpen(false);
            return;
        }

        // tab switching with the number row, Horion does the same
        if (vk >= '1' && vk <= '9')
        {
            const int idx = vk - '1';
            if (idx < static_cast<int>(ModuleCategoryNames.size())) gCategory = idx;
        }
    }

    // ----------------------------------------------------------------- render
    void renderArrayList()
    {
        if (!ImGui::GetCurrentContext()) return;
        auto* mm = moduleManager();
        if (!mm) return;

        ImFont* font = ImGui::GetFont();
        if (!font) return;
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        const ImVec2 screen = screenSize();

        float y = 40.f;
        for (auto& mod : mm->getModules())
        {
            if (!mod || mod->mHidden || !mod->mVisibleInArrayList.mValue) continue;
            mod->mArrayListAnim = Theme::approach(mod->mArrayListAnim, mod->mWantedState ? 1.f : 0.f, 10.f, frameTime());
            const float a = mod->mArrayListAnim;
            if (a < 0.02f) continue;

            const std::string label = mod->mName;
            const ImVec2 size = Theme::textSize(font, 13.f, label);
            const float w = size.x + 16.f;
            const float slide = 10.f * (1.f - a);
            const ImVec4 r(screen.x - w - 4.f + slide, y, screen.x - 4.f + slide, y + 17.f);

            dl->AddRectFilled(ImVec2(r.x, r.y), ImVec2(r.z, r.w), Theme::alpha(kTabStrip, 0.85f * a), 0.f);
            dl->AddRectFilled(ImVec2(r.z - 2.f, r.y), ImVec2(r.z, r.w), Theme::alpha(kAccent, a), 0.f);
            Theme::text(dl, font, 13.f, ImVec2(r.x + 7.f, r.y + 2.f), Theme::alpha(kText, a), label);
            y += 18.f * a;
        }
    }

    // The Horion style: one window, category strip on the left.
    void renderHorion(float anim);

    void onRender()
    {
        if (!ImGui::GetCurrentContext()) return;

        // While the menu is open the game must stay in "mouse released" mode.
        // Opening a chat or a pause overlay re-grabs it, which makes the camera
        // jump around while the menu is up, so the state is re-applied here.
        if (gOpenSelfPending)
        {
            gOpenSelfPending = false;
            setOpen(true);
        }

        if (gOpen)
        {
            safe("released mouse", []() {
                if (ClientInstance* ci = game())
                    if (ci->getMouseGrabbed()) ci->releaseMouse();
            });
            ImGui::GetIO().MouseDrawCursor = true;
        }

        renderArrayList();

        gAnim = Theme::approach(gAnim, gOpen ? 1.f : 0.f, gOpen ? 21.f : 26.f, frameTime());
        if (gAnim < 0.005f)
        {
            gScroll = 0;
            return;
        }

        // the wheel is read once per frame and handed to whichever style is up
        const float wheel = ImGui::GetIO().MouseWheel;
        gScroll = wheel > 0.f ? -1 : (wheel < 0.f ? 1 : 0);

        if (gSettings.mStyle == Style::Dropdown)
        {
            const float anim = Theme::clamp01(1.f - (1.f - gAnim) * (1.f - gAnim) * (1.f - gAnim));
            ModernGui::onRender(anim, 0.94f + 0.06f * anim, gScroll, gSettings.mBlur, 1.f);
            gScroll = 0;
            return;
        }

        renderHorion(Theme::clamp01(1.f - (1.f - gAnim) * (1.f - gAnim) * (1.f - gAnim)));
    }

    void renderHorion(float anim)
    {
        auto* mm = moduleManager();
        if (!mm) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        ImFont* font = pickFont(false);
        ImFont* bold = pickFont(true);
        if (!bold) bold = font;
        // No usable atlas (the first frames after injection): draw nothing and
        // open the menu on the next frame instead, rather than measuring text
        // with a font that is still being loaded.
        if (!font || font->ContainerAtlas == nullptr)
        {
            gOpenSelfPending = false;
            return;
        }

        const ImVec2 screen = screenSize();
        const ImVec2 mouse = ImGui::GetIO().MousePos;

        // no blur by default: Horion's gui is flat and the blur costs frames
        if (gSettings.mBlur > 0.01f)
        {
            dl->AddRectFilled(ImVec2(0, 0), screen, Theme::alpha(IM_COL32(0, 0, 0, 255), 0.25f * anim));
        }

        // ------------------------------------------------------- window size
        const auto modules = categoryModules();

        // the width follows the longest module name, like Horion's layout
        float contentW = 200.f;
        for (const auto& m : modules)
        {
            if (!m) continue;
            const float w = Theme::textSize(font, kTextSize, m->mName).x + 76.f;
            contentW = std::max(contentW, w);
        }
        float winW = kTabW + contentW;
        float winH = kTitleH + 12.f;
        for (const auto& m : modules)
        {
            if (!m) continue;
            winH += kRowH + settingsHeight(m.get());
        }
        winH = std::max(winH + kPad, 160.f);

        // fit the window into the screen, never let it hang off an edge
        const float fit = std::min({1.f, (screen.x - 8.f) / winW, (screen.y - 8.f) / winH});
        winW *= fit;
        winH *= fit;

        if (!gHasPosition)
        {
            gWindowPos = ImVec2((screen.x - winW) * 0.5f, (screen.y - winH) * 0.5f);
            gHasPosition = true;
        }
        gWindowPos.x = MathUtils::clamp(gWindowPos.x, 4.f, std::max(4.f, screen.x - winW - 4.f));
        gWindowPos.y = MathUtils::clamp(gWindowPos.y, 4.f, std::max(4.f, screen.y - winH - 4.f));

        // the whole window scales around its own centre while it opens
        const float scale = 0.97f + 0.03f * anim;
        const ImVec2 center(gWindowPos.x + winW * 0.5f, gWindowPos.y + winH * 0.5f);
        auto scaled = [&](const ImVec4& r) {
            return ImVec4(center.x + (r.x - center.x) * scale, center.y + (r.y - center.y) * scale,
                          center.x + (r.z - center.x) * scale, center.y + (r.w - center.y) * scale);
        };

        const ImVec4 window = scaled(ImVec4(gWindowPos.x, gWindowPos.y, gWindowPos.x + winW, gWindowPos.y + winH));
        const ImVec4 strip = scaled(ImVec4(gWindowPos.x, gWindowPos.y, gWindowPos.x + kTabW, gWindowPos.y + winH));
        const ImVec4 content = scaled(ImVec4(gWindowPos.x + kTabW, gWindowPos.y, gWindowPos.x + winW, gWindowPos.y + winH));

        // ---------------------------------------------------------- background
        dl->AddRectFilled(ImVec2(window.x, window.y), ImVec2(window.z, window.w), Theme::alpha(kBackground, anim));
        dl->AddRectFilled(ImVec2(strip.x, strip.y), ImVec2(strip.z, strip.w), Theme::alpha(kTabStrip, anim));
        dl->AddRect(ImVec2(window.x, window.y), ImVec2(window.z, window.w), Theme::alpha(kBorder, anim), 0.f, 0, 1.f);
        dl->AddLine(ImVec2(strip.z, strip.y), ImVec2(strip.z, strip.w), Theme::alpha(kBorder, anim), 1.f);

        // drag handle: the tab strip at the top, plus the header line of content
        const ImVec4 handle(window.x, window.y, window.z, window.y + kTitleH);
        if (mouseIn(handle) && ImGui::IsMouseClicked(0) && !gDragging)
        {
            gDragging = true;
            gDragStart = mouse;
            gWindowStart = gWindowPos;
        }

        // ------------------------------------------------------------- content
        dl->PushClipRect(ImVec2(content.x, content.y), ImVec2(content.z, content.w), true);
        {
            float y = content.y + 4.f;
            int drawn = 0;
            for (const auto& mod : modules)
            {
                if (!mod) continue;
                const bool last = ++drawn == static_cast<int>(modules.size());
                y += drawModule(dl, font, bold, mod.get(), content.x, y, content.z - content.x, last);
            }

            if (modules.empty())
                Theme::text(dl, font, kSmallText, ImVec2(content.x + 10.f, content.y + 10.f), kTextFaint,
                            "no modules in this category");
        }
        dl->PopClipRect();

        // the tab strip draws its own hit testing
        dl->PushClipRect(ImVec2(strip.x, strip.y), ImVec2(strip.z, strip.w), true);
        drawTabs(dl, font, bold, strip);
        dl->PopClipRect();

        // -------------------------------------------------------------- clicks
        if (!gDragging)
        {
            // left click: toggle the module, or open/close its settings with the cross
            float y = content.y + 4.f;
            for (const auto& mod : modules)
            {
                if (!mod) continue;
                const ImVec4 row(content.x, y, content.z, y + kRowH);
                const ImVec4 cross(content.z - 20.f, row.y, content.z - 2.f, row.w);
                const bool hovered = mouseIn(row);

                if (ImGui::IsMouseClicked(0))
                {
                    if (mouseIn(cross))
                    {
                        mod->showSettings = !mod->showSettings;
                    }
                    else if (hovered)
                    {
                        mod->toggle();
                        if (ClientInstance* ci = game())
                            safe("click sound", [ci, mod]() { ci->playUi("random.click", 0.6f, mod->mWantedState ? 1.6f : 1.1f); });
                    }
                }
                if (hovered && ImGui::IsMouseClicked(1)) gBindingModule = moduleIndex(mod.get());

                y += kRowH + settingsHeight(mod.get());
            }
        }

        // dragging the window around
        if (gDragging)
        {
            if (!ImGui::IsMouseDown(0))
            {
                gDragging = false;
            }
            else
            {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                gWindowPos = ImVec2(gWindowStart.x + (mouse.x - gDragStart.x), gWindowStart.y + (mouse.y - gDragStart.y));
                // the clamp next frame pulls the window back inside the screen
            }
        }

        if (gBindingModule >= 0) drawBindPopup(dl, font, bold);
    }

    // ------------------------------------------------------------ preferences
    void setStyleFromIndex(int index) { gSettings.mStyle = index == 1 ? Style::Horion : Style::Dropdown; }

    int styleCount() { return 2; }

    const char* styleName(int index) { return index == 1 ? "Horion" : "Dropdown"; }
} // namespace ClickGui
