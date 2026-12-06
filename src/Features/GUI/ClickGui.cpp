//
// ClickGui.cpp - the in-game menu.
//
// Layout (the whole window is scaled around its own centre while it animates):
//
//   +------------+--------------------------------------------------+
//   |  auralb    |  Combat                             search box   |
//   |            |  +----------------+  +----------------+        |
//   |  Combat    |  | KillAura   (o) |  | Reach      (o) |        |
//   |  Movement  |  | strafe        |  |               |        |
//   |  Player    |  +----------------+  +----------------+        |
//   |  Visual    |                                                  |
//   |  World     |                                                  |
//   |  Misc      |                                                  |
//   |  Config    |                                                  |
//   +------------+--------------------------------------------------+
//
// Shift opens and closes it by default (configurable through gSettings.mKey).
// While it is open the mouse is released and the game does not receive input.
//

#include <imgui_internal.h>
#include "ClickGui.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

#include <build_info.h>

#include <AuraLB.hpp>
#include <Features/FeatureManager.hpp>
#include <Features/GUI/Theme.hpp>
#include <Features/Modules/Module.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <Features/Modules/Setting.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/FontHelper.hpp>
#include <Utils/Keyboard.hpp>
#include <Utils/MiscUtils/D2D.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>
#include <Utils/MiscUtils/MathUtils.hpp>

namespace ClickGui
{
    Settings gSettings{};

    namespace
    {
        // ---------------------------------------------------------------- state
        bool gOpen = false;
        float gAnim = 0.f; // 0 closed .. 1 open
        int gCategory = 0;
        int gBindingModule = -1; // index into the module list

        bool gDragging = false;
        ImVec2 gDragStart{};
        ImVec2 gWindowStart{};
        ImVec2 gWindowPos{};
        bool gHasPosition = false;

        bool gEditingText = false;
        char gSearch[64] = {};

        std::map<std::string, float> gRowAnim;     // module card highlight
        std::map<std::string, float> gExpandAnim;  // settings panel height
        std::map<std::string, float> gToggleAnim;  // switches

        constexpr float kSidebarW = 172.f;
        constexpr float kHeaderH = 64.f;
        constexpr float kRowH = 48.f;
        constexpr float kGap = 10.f;
        constexpr float kPad = 18.f;
        constexpr int kColumns = 2;
        constexpr int kCategoryCount = 6;

        // -------------------------------------------------------------- helpers
        ImVec2 screenSize()
        {
            if (auto* ci = ClientInstance::get())
                if (auto* gui = ci->getGuiData())
                    return ImVec2(gui->mResolution.x, gui->mResolution.y);
            return ImGui::GetIO().DisplaySize;
        }

        float frameTime() { return ImGui::GetIO().DeltaTime; }

        bool pointIn(const ImVec4& r, const ImVec2& p) { return p.x >= r.x && p.y >= r.y && p.x <= r.z && p.y <= r.w; }
        bool mouseIn(const ImVec4& r) { return pointIn(r, ImGui::GetIO().MousePos); }

        std::string toLower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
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
            case VK_PRIOR: return "PGUP";
            case VK_NEXT: return "PGDN";
            case VK_UP: return "UP";
            case VK_DOWN: return "DOWN";
            case VK_LEFT: return "LEFT";
            case VK_RIGHT: return "RIGHT";
            case VK_OEM_3: return "~";
            case VK_OEM_MINUS: return "-";
            case VK_OEM_PLUS: return "=";
            default: break;
            }
            if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
            if (vk >= '0' && vk <= '9') return std::string(1, static_cast<char>(vk));
            if (vk >= 'A' && vk <= 'Z') return std::string(1, static_cast<char>(vk));
            if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "NUM" + std::to_string(vk - VK_NUMPAD0);
            return "K" + std::to_string(vk);
        }

        ModuleManager* moduleManager()
        {
            if (!gFeatureManager || !gFeatureManager->mModuleManager) return nullptr;
            return gFeatureManager->mModuleManager.get();
        }

        std::vector<std::shared_ptr<Module>> visibleModules(bool filtered = true)
        {
            std::vector<std::shared_ptr<Module>> out;
            auto* mm = moduleManager();
            if (!mm) return out;
            const std::string filter = filtered ? toLower(std::string(gSearch)) : std::string();
            for (auto& mod : mm->getModules())
            {
                if (!mod || mod->mHidden) continue;
                if (!filter.empty() && toLower(mod->mName).find(filter) == std::string::npos) continue;
                out.push_back(mod);
            }
            return out;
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

        ImFont* pickFont(bool bold)
        {
            ImFont* f = FontHelper::getFont(false, bold, true);
            if (!f) f = FontHelper::getFont(false, bold, false);
            if (!f) f = ImGui::GetFont();
            if (f) ImGui::SetCurrentFont(f);
            return f;
        }

        int countEnabled(int category)
        {
            int on = 0;
            if (auto* mm = moduleManager())
                for (auto& m : mm->getModules())
                    if (m && static_cast<int>(m->mCategory) == category && m->mWantedState) ++on;
            return on;
        }

        float settingsHeight(const Module* mod)
        {
            if (!mod->showSettings) return 0.f;
            float h = 6.f;
            for (const auto* s : mod->mSettings)
            {
                if (!s) continue;
                h += 27.f;
                if (s->mType == SettingType::Enum)
                    h += 21.f * static_cast<float>(reinterpret_cast<const EnumSetting*>(s)->mValues.size());
            }
            return h;
        }

        // ------------------------------------------------------------ settings
        void drawSetting(ImDrawList* dl, ImFont* font, Module* mod, Setting* setting, const ImVec4& row)
        {
            const float rowH = 27.f;
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const std::string id = mod->mName + "." + setting->mName;

            switch (setting->mType)
            {
            case SettingType::Bool:
            {
                auto* b = reinterpret_cast<BoolSetting*>(setting);
                const bool hovered = mouseIn(row);
                Theme::text(dl, font, 13.f, ImVec2(row.x + 4.f, row.y + 5.f),
                            hovered ? Theme::ColText : Theme::ColTextDim, setting->mName);
                float& a = gToggleAnim[id];
                a = Theme::approach(a, b->mValue ? 1.f : 0.f, 15.f, frameTime());
                Theme::pill(dl, ImVec2(row.z - 20.f, row.y + rowH * 0.5f), 30.f, 15.f, a, hovered);
                if (hovered && ImGui::IsMouseClicked(0)) b->mValue = !b->mValue;
                break;
            }
            case SettingType::Number:
            {
                auto* n = reinterpret_cast<NumberSetting*>(setting);
                const float range = n->mMax - n->mMin;
                const float t = range <= 0.f ? 0.f : MathUtils::clamp((n->mValue - n->mMin) / range, 0.f, 1.f);
                const ImVec4 track = ImVec4(row.x + 4.f, row.y + 21.f, row.z - 4.f, row.y + 25.f);
                const bool hovered = mouseIn(ImVec4(row.x, row.y, row.z, row.y + rowH));

                if (hovered && ImGui::IsMouseDown(0) && !gDragging)
                {
                    const float nt = (mouse.x - track.x) / std::max(1.f, track.z - track.x);
                    float nv = n->mMin + range * Theme::clamp01(nt);
                    if (n->mStep > 0.f) nv = std::round(nv / n->mStep) * n->mStep;
                    n->mValue = MathUtils::clamp(nv, n->mMin, n->mMax);
                }

                Theme::text(dl, font, 13.f, ImVec2(row.x + 4.f, row.y + 2.f),
                            hovered ? Theme::ColText : Theme::ColTextDim, setting->mName);
                std::string value = std::to_string(std::round(n->mValue * 100.f) / 100.f);
                if (value.size() > 6) value = value.substr(0, 6);
                Theme::text(dl, font, 12.f,
                            ImVec2(row.z - 4.f - Theme::textSize(font, 12.f, value).x, row.y + 3.f),
                            Theme::ColTextFaint, value);
                Theme::slider(dl, track, t, hovered, hovered && ImGui::IsMouseDown(0));
                break;
            }
            case SettingType::Enum:
            {
                auto* e = reinterpret_cast<EnumSetting*>(setting);
                float& anim = gToggleAnim[id + ".open"];
                anim = Theme::approach(anim, setting->enumExtended ? 1.f : 0.f, 16.f, frameTime());

                const bool hovered = mouseIn(row);
                Theme::text(dl, font, 13.f, ImVec2(row.x + 4.f, row.y + 5.f),
                            hovered ? Theme::ColText : Theme::ColTextDim, setting->mName);
                const int idx = e->mValues.empty()
                                    ? -1
                                    : MathUtils::clamp(e->mValue, 0, static_cast<int>(e->mValues.size()) - 1);
                const std::string current = idx >= 0 ? e->mValues[idx] : "";
                const ImVec2 cs = Theme::textSize(font, 12.f, current);
                Theme::text(dl, font, 12.f, ImVec2(row.z - 22.f - cs.x, row.y + 6.f), Theme::ColTextFaint, current);
                Theme::chevron(dl, ImVec2(row.z - 12.f, row.y + rowH * 0.5f), 4.f, anim, Theme::ColTextFaint);
                if (hovered && ImGui::IsMouseClicked(0)) setting->enumExtended = !setting->enumExtended;

                if (setting->enumExtended)
                {
                    float y = row.y + rowH;
                    for (int i = 0; i < static_cast<int>(e->mValues.size()); ++i)
                    {
                        const ImVec4 opt = ImVec4(row.x + 12.f, y, row.z - 4.f, y + 21.f);
                        const bool sel = e->mValue == i;
                        const bool oHover = mouseIn(opt);
                        if (sel || oHover) Theme::rect(dl, opt, sel ? Theme::ColCardOn : Theme::ColCardHover, 5.f);
                        Theme::text(dl, font, 12.f, ImVec2(opt.x + 8.f, opt.y + 4.f),
                                    sel ? Theme::accent(0.25f) : (oHover ? Theme::ColText : Theme::ColTextFaint),
                                    e->mValues[i]);
                        if (oHover && ImGui::IsMouseClicked(0))
                        {
                            e->mValue = i;
                            setting->enumExtended = false;
                        }
                        y += 21.f;
                    }
                }
                break;
            }
            case SettingType::Color:
            {
                auto* c = reinterpret_cast<ColorSetting*>(setting);
                const bool hovered = mouseIn(row);
                Theme::text(dl, font, 13.f, ImVec2(row.x + 4.f, row.y + 5.f),
                            hovered ? Theme::ColText : Theme::ColTextDim, setting->mName);
                const ImVec4 sw = ImVec4(row.z - 34.f, row.y + 6.f, row.z - 4.f, row.y + 21.f);
                dl->AddRectFilled(ImVec2(sw.x, sw.y), ImVec2(sw.z, sw.w),
                                  IM_COL32(static_cast<int>(c->mValue[0] * 255.f),
                                           static_cast<int>(c->mValue[1] * 255.f),
                                           static_cast<int>(c->mValue[2] * 255.f),
                                           static_cast<int>(c->mValue[3] * 255.f)),
                                  4.f);
                Theme::stroke(dl, sw, Theme::ColStroke, 4.f);
                break;
            }
            default:
                break;
            }
        }

        // --------------------------------------------------------------- cards
        void drawModule(ImDrawList* dl, ImFont* font, ImFont* bold, Module* mod, float x, float y, float w,
                        float& outHeight)
        {
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const ImVec4 card = ImVec4(x, y, x + w, y + kRowH);
            const bool hovered = mouseIn(card) && !gDragging;
            const bool enabled = mod->mWantedState;
            const std::string& name = mod->mName;

            float& rowAnim = gRowAnim[name];
            rowAnim = Theme::approach(rowAnim, enabled ? 1.f : 0.f, 12.f, frameTime());

            if (enabled)
                Theme::gradientRect(dl, card, Theme::alpha(Theme::ColAccent, 0.18f + 0.10f * rowAnim),
                                    Theme::alpha(Theme::ColAccent2, 0.02f));
            Theme::rect(dl, card, hovered ? Theme::ColCardHover : Theme::ColCard, 10.f);
            if (rowAnim > 0.02f || hovered)
                Theme::stroke(dl, card,
                              Theme::alpha(Theme::accent(0.4f), 0.6f * std::max(rowAnim, hovered ? 0.3f : 0.f)), 10.f);

            if (rowAnim > 0.02f)
            {
                dl->PushClipRect(ImVec2(card.x, card.y + 6.f), ImVec2(card.x + 6.f, card.w - 6.f), true);
                dl->AddRectFilled(ImVec2(card.x, card.y + 10.f), ImVec2(card.x + 3.f, card.w - 10.f),
                                  Theme::alpha(Theme::accent(0.4f), rowAnim), 2.f);
                dl->PopClipRect();
            }

            Theme::text(dl, bold, 14.f, ImVec2(card.x + 14.f, card.y + 8.f),
                        enabled ? Theme::ColText : Theme::ColTextDim, name);

            std::string sub = mod->getSettingDisplay();
            if (sub.empty()) sub = mod->mDescription;
            if (sub.size() > 42) sub = sub.substr(0, 40) + "..";
            Theme::text(dl, font, 11.5f, ImVec2(card.x + 14.f, card.y + 26.f), Theme::ColTextFaint, sub);

            float& toggle = gToggleAnim[name + ".mod"];
            toggle = Theme::approach(toggle, enabled ? 1.f : 0.f, 13.f, frameTime());
            Theme::pill(dl, ImVec2(card.z - 27.f, card.y + 20.f), 34.f, 17.f, toggle, hovered);

            // keybind chip, bottom left of the card
            if (gSettings.mShowBinds && mod->mKey != 0)
            {
                const std::string bind = keyName(mod->mKey);
                const ImVec2 bs = Theme::textSize(font, 10.f, bind);
                const ImVec4 chip = ImVec4(card.x + 14.f, card.w - 16.f, card.x + 20.f + bs.x, card.w - 5.f);
                Theme::rect(dl, chip, Theme::alpha(Theme::ColTrack, 0.8f), 4.f);
                Theme::text(dl, font, 10.f, ImVec2(chip.x + 3.f, chip.y + 0.5f), Theme::ColTextFaint, bind);
            }

            // settings chevron, bottom right
            const ImVec4 gear = ImVec4(card.z - 30.f, card.w - 20.f, card.z - 12.f, card.w - 6.f);
            Theme::chevron(dl, ImVec2((gear.x + gear.z) * 0.5f, (gear.y + gear.w) * 0.5f), 3.6f,
                           mod->showSettings ? 1.f : 0.f,
                           mouseIn(gear) ? Theme::ColText : Theme::ColTextFaint);

            if (ImGui::IsMouseClicked(0) && !gDragging)
            {
                if (mouseIn(gear))
                {
                    mod->showSettings = !mod->showSettings;
                }
                else if (hovered)
                {
                    mod->toggle();
                    if (auto* ci = ClientInstance::get())
                        ci->playUi("random.click", 0.7f, mod->mWantedState ? 1.7f : 1.2f);
                }
            }
            if (hovered && ImGui::IsMouseClicked(1)) gBindingModule = moduleIndex(mod);

            float total = kRowH;
            float& expand = gExpandAnim[name];
            expand = Theme::approach(expand, settingsHeight(mod), 16.f, frameTime());
            if (expand > 1.f)
            {
                const ImVec4 panel = ImVec4(x, y + kRowH + 4.f, x + w, y + kRowH + 4.f + expand);
                Theme::rect(dl, panel, Theme::alpha(IM_COL32(0, 0, 0, 255), 0.22f), 9.f);
                Theme::stroke(dl, panel, Theme::ColStroke, 9.f);

                dl->PushClipRect(ImVec2(panel.x, panel.y), ImVec2(panel.z, panel.w), true);
                float sy = panel.y + 3.f;
                for (auto* s : mod->mSettings)
                {
                    if (!s) continue;
                    const ImVec4 row = ImVec4(panel.x + 6.f, sy, panel.z - 8.f, sy + 27.f);
                    drawSetting(dl, font, mod, s, row);
                    sy += 27.f;
                    if (s->mType == SettingType::Enum && s->enumExtended)
                        sy += 21.f * static_cast<float>(reinterpret_cast<EnumSetting*>(s)->mValues.size());
                }
                dl->PopClipRect();
                total += expand + 4.f;
            }

            outHeight = total + kGap;
        }

        void drawSidebar(ImDrawList* dl, ImFont* font, ImFont* bold, const ImVec4& sidebar, const ImVec4& window)
        {
            const ImVec2 mouse = ImGui::GetIO().MousePos;

            // brand mark
            dl->AddRectFilledMultiColor(ImVec2(sidebar.x + 18.f, sidebar.y + 22.f),
                                        ImVec2(sidebar.x + 36.f, sidebar.y + 40.f), Theme::ColAccent, Theme::ColAccent2,
                                        Theme::ColAccent2, Theme::ColAccent);
            Theme::text(dl, bold, 19.f, ImVec2(sidebar.x + 46.f, sidebar.y + 21.f), Theme::ColText, "auralb");
            Theme::text(dl, font, 10.5f, ImVec2(sidebar.x + 47.f, sidebar.y + 42.f), Theme::ColTextFaint,
                        "bedrock client");

            float y = sidebar.y + kHeaderH + 12.f;
            for (int i = 0; i < kCategoryCount && i < static_cast<int>(ModuleCategoryNames.size()); ++i)
            {
                const ImVec4 item = ImVec4(sidebar.x + 12.f, y, sidebar.z - 12.f, y + 34.f);
                const bool hovered = mouseIn(item) && !gDragging;
                float& anim = gRowAnim["cat" + std::to_string(i)];
                anim = Theme::approach(anim, gCategory == i ? 1.f : 0.f, 14.f, frameTime());

                if (anim > 0.02f)
                {
                    Theme::rect(dl, item, Theme::alpha(Theme::ColAccent, 0.16f * anim), 8.f);
                    dl->AddRectFilled(ImVec2(item.x, item.y + 8.f), ImVec2(item.x + 2.5f, item.w - 8.f),
                                      Theme::alpha(Theme::accent(0.4f), anim));
                }
                if (hovered && anim < 0.5f) Theme::rect(dl, item, Theme::ColCard, 8.f);

                Theme::text(dl, anim > 0.5f ? bold : font, 13.5f, ImVec2(item.x + 14.f, item.y + 9.f),
                            Theme::lerpColor(Theme::ColTextDim, Theme::ColText, anim), ModuleCategoryNames[i]);

                const int on = countEnabled(i);
                if (on > 0)
                {
                    const std::string badge = std::to_string(on);
                    const float bw = Theme::textSize(font, 10.f, badge).x + 8.f;
                    const ImVec4 bb = ImVec4(item.z - bw - 2.f, item.y + 11.f, item.z - 2.f, item.y + 23.f);
                    Theme::rect(dl, bb, Theme::alpha(Theme::ColAccent, 0.35f + 0.3f * anim), 6.f);
                    Theme::text(dl, font, 10.f, ImVec2(bb.x + 4.f, bb.y - 1.f), IM_COL32(255, 255, 255, 235), badge);
                }

                if (hovered && ImGui::IsMouseClicked(0)) gCategory = i;
                y += 38.f;
            }

            // footer
            const float fy = sidebar.w - 52.f;
            Theme::text(dl, font, 11.f, ImVec2(sidebar.x + 18.f, fy), Theme::ColTextFaint, "AuraLB");
            Theme::text(dl, font, 10.5f, ImVec2(sidebar.x + 18.f, fy + 14.f), Theme::alpha(Theme::ColTextFaint, 0.7f),
                        std::string("v") + AURALB_VERSION);
            const std::string hint = keyName(gSettings.mKey) + " closes";
            Theme::text(dl, font, 10.5f,
                        ImVec2(sidebar.z - 18.f - Theme::textSize(font, 10.5f, hint).x, fy + 14.f),
                        Theme::alpha(Theme::ColTextFaint, 0.7f), hint);

            // drag handle: the whole sidebar
            if (mouseIn(ImVec4(window.x, window.y, window.x + kSidebarW, window.y + kHeaderH)) &&
                ImGui::IsMouseClicked(0))
            {
                gDragging = true;
                gDragStart = mouse;
                gWindowStart = gWindowPos;
            }
        }

        void drawBindPopup(ImDrawList* dl, ImFont* font, ImFont* bold)
        {
            const ImVec2 screen = screenSize();
            const ImVec4 popup =
                ImVec4(screen.x * 0.5f - 155.f, screen.y * 0.5f - 52.f, screen.x * 0.5f + 155.f, screen.y * 0.5f + 52.f);
            dl->AddShadowRect(ImVec2(popup.x, popup.y), ImVec2(popup.z, popup.w), IM_COL32(0, 0, 0, 150), 40.f,
                              ImVec2(0, 6.f), 0, 12.f);
            Theme::rect(dl, popup, Theme::ColPanel, 12.f);
            Theme::stroke(dl, popup, Theme::ColStroke, 12.f);

            auto* mm = moduleManager();
            const bool valid = mm && gBindingModule >= 0 && gBindingModule < static_cast<int>(mm->getModules().size());
            const std::string name = valid ? mm->getModules()[gBindingModule]->mName : "module";
            const std::string current = valid ? keyName(mm->getModules()[gBindingModule]->mKey) : "none";

            Theme::text(dl, bold, 15.f, ImVec2(popup.x + 20.f, popup.y + 16.f), Theme::ColText, "Bind " + name);
            Theme::text(dl, font, 12.f, ImVec2(popup.x + 20.f, popup.y + 40.f), Theme::ColTextDim,
                        "Press a key to bind it.");
            Theme::text(dl, font, 11.f, ImVec2(popup.x + 20.f, popup.y + 62.f), Theme::ColTextFaint,
                        "currently: " + current + "   -   ESC / DEL clears");

            dl->AddRectFilledMultiColor(ImVec2(popup.x + 20.f, popup.w - 12.f),
                                        ImVec2(popup.x + 20.f + 60.f, popup.w - 10.f), Theme::ColAccent,
                                        Theme::ColAccent2, Theme::ColAccent2, Theme::ColAccent);
        }
    } // namespace

    // -------------------------------------------------------------- lifecycle
    void init()
    {
        gOpen = false;
        gAnim = 0.f;
        gCategory = 0;
        gSearch[0] = 0;
        gBindingModule = -1;
        gDragging = false;
        gHasPosition = false;
        gRowAnim.clear();
        gExpandAnim.clear();
        gToggleAnim.clear();
    }

    void shutdown()
    {
        if (gOpen) setOpen(false);
        gRowAnim.clear();
        gExpandAnim.clear();
        gToggleAnim.clear();
    }

    bool isOpen() { return gOpen; }
    bool isBindingKey() { return gBindingModule >= 0; }

    void setOpen(bool open)
    {
        if (open == gOpen) return;
        gOpen = open;
        if (auto* ci = ClientInstance::get())
        {
            if (open)
            {
                ci->setDisableInput(true);
                ci->releaseMouse();
            }
            else
            {
                ci->setDisableInput(false);
                ci->grabMouse();
            }
        }
        if (!open) gBindingModule = -1;
        ImGui::GetIO().MouseDrawCursor = open;
    }

    void toggle() { setOpen(!gOpen); }

    // ------------------------------------------------------------------ input
    void onKey(int vk, bool down)
    {
        if (vk == 0) return;

        // a key was pressed while waiting for a bind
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
                    else if (vk != gSettings.mKey) mod->mKey = vk;
                }
            }
            gBindingModule = -1;
            return;
        }

        if (!down) return;

        if (vk == gSettings.mKey)
        {
            toggle();
            return;
        }
        if (!gOpen) return;

        if (vk == VK_ESCAPE)
        {
            if (gSearch[0] != 0)
            {
                gSearch[0] = 0;
                gEditingText = false;
            }
            else
            {
                setOpen(false);
            }
            return;
        }
        if (vk == VK_BACK)
        {
            const size_t len = std::strlen(gSearch);
            if (len > 0)
            {
                gSearch[len - 1] = 0;
                return;
            }
        }
        if (vk == VK_RETURN)
        {
            gEditingText = false;
            return;
        }
        if (vk >= 'A' && vk <= 'Z')
        {
            const size_t len = std::strlen(gSearch);
            if (len + 1 < sizeof(gSearch))
            {
                gSearch[len] = static_cast<char>(vk);
                gSearch[len + 1] = 0;
            }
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
            const ImVec2 size = Theme::textSize(font, 12.5f, label);
            const float w = size.x + 22.f;
            const float slide = 10.f * (1.f - a);
            const ImVec4 r = ImVec4(screen.x - w - 6.f + slide, y, screen.x - 6.f + slide, y + 18.f);

            Theme::rect(dl, r, Theme::alpha(IM_COL32(0, 0, 0, 255), 0.45f * a), 4.f);
            dl->AddRectFilledMultiColor(ImVec2(r.z - 3.f, r.y + 2.f), ImVec2(r.z - 1.f, r.w - 2.f),
                                        Theme::alpha(Theme::ColAccent, a), Theme::alpha(Theme::ColAccent2, a),
                                        Theme::alpha(Theme::ColAccent2, a), Theme::alpha(Theme::ColAccent, a));
            Theme::text(dl, font, 12.5f, ImVec2(r.x + 7.f, r.y + 2.f), Theme::alpha(Theme::ColText, a), label);
            y += 20.f * a;
        }
    }

    void onRender()
    {
        if (!ImGui::GetCurrentContext()) return;

        renderArrayList();

        gAnim = Theme::approach(gAnim, gOpen ? 1.f : 0.f, gOpen ? 18.f : 22.f, frameTime());
        if (gAnim < 0.005f) return;

        auto* mm = moduleManager();
        if (!mm) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        ImFont* font = pickFont(false);
        ImFont* bold = pickFont(true);
        if (!bold) bold = font;
        if (!font) return;

        const ImVec2 screen = screenSize();
        const ImVec2 mouse = ImGui::GetIO().MousePos;

        const float anim = Theme::clamp01(1.f - (1.f - gAnim) * (1.f - gAnim) * (1.f - gAnim)); // ease out cubic
        const float scale = 0.95f + 0.05f * anim;

        // dim the game, then blur it
        dl->AddRectFilled(ImVec2(0, 0), screen, Theme::alpha(IM_COL32(4, 5, 10, 255), 0.60f * anim));
        if (gSettings.mBlur > 0.01f)
            D2D::addBlur(dl, gSettings.mBlur * anim, ImVec4(0.f, 0.f, screen.x, screen.y), 0.f);

        // window geometry
        const float winW = 720.f * gSettings.mScale;
        const float winH = 452.f * gSettings.mScale;
        if (!gHasPosition)
        {
            gWindowPos = ImVec2(screen.x * 0.5f - winW * 0.5f, screen.y * 0.5f - winH * 0.5f);
            gHasPosition = true;
        }
        // the window is kept completely on screen: both edges are clamped, and if
        // the game window is smaller than the menu the menu is scaled down so it
        // always fits instead of hanging off the edge
        const float maxW = winW > screen.x - 8.f ? std::max(320.f, screen.x - 8.f) : winW;
        const float maxH = winH > screen.y - 8.f ? std::max(240.f, screen.y - 8.f) : winH;
        const float fit = std::min(maxW / winW, maxH / winH);
        const float drawW = winW * fit;
        const float drawH = winH * fit;
        gWindowPos.x = MathUtils::clamp(gWindowPos.x, 4.f, std::max(4.f, screen.x - drawW - 4.f));
        gWindowPos.y = MathUtils::clamp(gWindowPos.y, 4.f, std::max(4.f, screen.y - drawH - 4.f));

        const ImVec2 origin(gWindowPos.x + drawW * 0.5f, gWindowPos.y + drawH * 0.5f);
        auto scaled = [&](const ImVec4& r) {
            return ImVec4(origin.x + (r.x - origin.x) * scale, origin.y + (r.y - origin.y) * scale,
                          origin.x + (r.z - origin.x) * scale, origin.y + (r.w - origin.y) * scale);
        };

        const ImVec4 window(gWindowPos.x, gWindowPos.y, gWindowPos.x + drawW, gWindowPos.y + drawH);
        const ImVec4 win = scaled(window);
        const ImVec4 sidebar = scaled(ImVec4(window.x, window.y, window.x + kSidebarW, window.w));
        const ImVec4 content = scaled(ImVec4(window.x + kSidebarW, window.y, window.z, window.w));

        // panel
        dl->AddShadowRect(ImVec2(win.x, win.y), ImVec2(win.z, win.w), IM_COL32(0, 0, 0, 165), 70.f, ImVec2(0, 12.f), 0,
                          16.f);
        Theme::rect(dl, win, Theme::alpha(Theme::ColPanel, anim), 16.f);

        // sidebar body (rounded only on the left: clip to the panel)
        dl->PushClipRect(ImVec2(win.x, win.y), ImVec2(win.z, win.w), true);
        dl->AddRectFilled(ImVec2(sidebar.x, sidebar.y), ImVec2(sidebar.z, sidebar.w),
                          Theme::alpha(Theme::ColSidebar, anim), 16.f);
        dl->AddRect(ImVec2(sidebar.x, sidebar.y), ImVec2(sidebar.z, sidebar.w), Theme::alpha(Theme::ColStroke, anim),
                    16.f, ImDrawFlags_RoundCornersAll, 1.f);
        dl->AddLine(ImVec2(sidebar.z, sidebar.y + 1.f), ImVec2(sidebar.z, sidebar.w - 1.f),
                    Theme::alpha(Theme::ColStroke, anim));
        dl->PopClipRect();
        Theme::stroke(dl, win, Theme::alpha(Theme::ColStroke, anim), 16.f);

        // header text
        const std::string title = (gCategory >= 0 && gCategory < static_cast<int>(ModuleCategoryNames.size()))
                                      ? ModuleCategoryNames[gCategory]
                                      : "Modules";
        Theme::text(dl, bold, 22.f, ImVec2(content.x + kPad, content.y + 16.f), Theme::alpha(Theme::ColText, anim),
                    title);

        int shown = 0;
        for (auto& m : visibleModules())
            if (m && static_cast<int>(m->mCategory) == gCategory) ++shown;
        Theme::text(dl, font, 11.5f, ImVec2(content.x + kPad + 1.f, content.y + 43.f),
                    Theme::alpha(Theme::ColTextFaint, anim),
                    std::to_string(shown) + (shown == 1 ? " module" : " modules"));

        // search box
        const ImVec4 search = scaled(ImVec4(window.z - 216.f, window.y + 17.f, window.z - 20.f, window.y + 41.f));
        const bool searchHover = mouseIn(search);
        if (searchHover && ImGui::IsMouseClicked(0)) gEditingText = true;
        else if (ImGui::IsMouseClicked(0) && !searchHover) gEditingText = false;

        Theme::rect(dl, search, Theme::alpha(searchHover || gEditingText ? Theme::ColCardHover : Theme::ColCard, anim), 7.f);
        if (gEditingText) Theme::stroke(dl, search, Theme::alpha(Theme::ColAccent, anim), 7.f);
        if (gSearch[0] == 0 && !gEditingText)
        {
            Theme::text(dl, font, 11.5f, ImVec2(search.x + 9.f, search.y + 6.f), Theme::alpha(Theme::ColTextFaint, anim),
                        "search (type to filter)");
        }
        else
        {
            const std::string query = gSearch;
            Theme::text(dl, font, 11.5f, ImVec2(search.x + 9.f, search.y + 6.f), Theme::alpha(Theme::ColText, anim), query);
            if (gEditingText && std::fmod(ImGui::GetTime(), 1.f) < 0.55f)
            {
                const float cx = search.x + 9.f + Theme::textSize(font, 11.5f, query).x + 1.f;
                dl->AddLine(ImVec2(cx, search.y + 5.f), ImVec2(cx, search.w - 6.f), Theme::alpha(Theme::ColText, anim));
            }
        }

        // modules
        dl->PushClipRect(ImVec2(content.x, content.y + 54.f), ImVec2(content.z, content.w - 10.f), true);
        {
            const float gridW = (content.z - content.x) - kPad * 2.f;
            const float colW = (gridW - kGap * (kColumns - 1)) / kColumns;
            const float colX[kColumns] = {content.x + kPad, content.x + kPad + colW + kGap};
            float colY[kColumns] = {content.y + 62.f, content.y + 62.f};

            int drawn = 0;
            for (auto& mod : visibleModules())
            {
                if (!mod || static_cast<int>(mod->mCategory) != gCategory) continue;
                const int col = drawn % kColumns;
                float h = 0.f;
                drawModule(dl, font, bold, mod.get(), colX[col], colY[col], colW, h);
                colY[col] += h;
                ++drawn;
            }

            if (drawn == 0)
            {
                const std::string msg = gSearch[0] == 0 ? "no modules registered here yet" : "nothing matches that search";
                Theme::text(dl, font, 13.f,
                            ImVec2(content.x + (content.z - content.x) * 0.5f - Theme::textSize(font, 13.f, msg).x * 0.5f,
                                   content.y + 150.f),
                            Theme::alpha(Theme::ColTextFaint, anim), msg);
            }
        }
        dl->PopClipRect();

        drawSidebar(dl, font, bold, sidebar, window);

        // dragging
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
                // the clamp at the top of the frame pulls the window back inside
                // the screen, this keeps the drag itself from overshooting
                gHasPosition = true;
            }
        }

        if (gBindingModule >= 0) drawBindPopup(dl, font, bold);
    }
} // namespace ClickGui
