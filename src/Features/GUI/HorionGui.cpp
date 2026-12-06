#include "HorionGui.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include <imgui.h>

#include <Features/FeatureManager.hpp>
#include <Features/GUI/Theme.hpp>
#include <Features/Modules/Module.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>
#include <Utils/CrashGuard.hpp>
#include <Utils/FontHelper.hpp>

//
// Horion's click gui, ported.
//
// The layout and the interaction model are Horion's (see Horion/Menu/ClickGui.cpp
// in the horion client repository):
//
//   * one window per category, drawn simultaneously, at windowSize.x / 7 * index,
//     y = 4
//   * the window is exactly as wide as its longest entry plus its padding
//   * the header carries the category name and a plus / minus cross; right
//     clicking it folds the whole window away, dragging it moves the window
//   * a module row is background + name; hovering it shows its tooltip in the
//     bottom left corner; left click toggles it, right click opens its settings
//   * the settings rows are prefixed with a 5px indent, a checkbox for booleans,
//     "Name:" + drop down for enums, "Name:" + a filled slider with the value
//     drawn in the middle for numbers
//   * when anything overflows the window it becomes scrollable with the wheel,
//     and the panel is cut off at 75% of the game height
//
// The measurements are the same as Horion's, converted to pixels: Horion works in
// units of a 10px tall font, so one of its units is kUnit pixels here, and
// kUnit follows the interface scale setting. That is what keeps the text the
// size the user asked for while every proportion stays Horion's.
//
namespace HorionGui
{
    namespace
    {
        // ---------------------------------------------------------- constants
        // Horion's ClickGui.cpp constants, in its own units.
        constexpr float kTextSizeUnits = 1.0f;   // textSize
        constexpr float kTextPadXUnits = 2.0f;   // textPaddingX
        constexpr float kTextPadYUnits = 1.0f;   // textPaddingY
        constexpr float kCatMarginUnits = 0.5f;  // categoryMargin
        constexpr float kPadRightUnits = 13.5f;  // paddingRight

        // One Horion unit in pixels. 10 units is one text row, and a row of this
        // interface is 26px to keep the type readable (the font is bigger than
        // Horion's by design), so a unit is 2.6px.
        constexpr float kUnit = 2.6f;

        // Everything below is expressed through these, so the whole menu follows
        // the interface scale instead of only the type.
        float gScale = 1.f;

        float textH() { return 10.f * kUnit * gScale; }
        float rowH() { return textH() + kTextPadYUnits * 2.f * kUnit * gScale; }
        float padX() { return kTextPadXUnits * kUnit * gScale; }
        float padY() { return kTextPadYUnits * kUnit * gScale; }
        float catMargin() { return kCatMarginUnits * kUnit * gScale; }
        float padRight() { return kPadRightUnits * kUnit * gScale; }
        float crossSize() { return textH() / 2.f; }
        constexpr float kCrossWidth = 0.2f;
        float textScale() { return kTextSizeUnits * kUnit * gScale; }
        float minWindowWidth() { return 30.f * kUnit * gScale; }
        constexpr float kCutoff = 0.75f; // of the game height

        // Horion's palette: one dark background, a slightly lighter hover, white
        // text, grey for the settings.
        inline constexpr ImU32 kBackground = IM_COL32(18, 18, 18, 255); // moduleColor
        inline constexpr ImU32 kSelected = IM_COL32(38, 38, 38, 255);   // selectedModuleColor
        inline constexpr ImU32 kEnabled = IM_COL32(28, 28, 28, 255);    // enabledModuleColor
        inline constexpr ImU32 kBright = IM_COL32(72, 72, 72, 255);     // brightModuleBlendColor
        inline constexpr ImU32 kSettingSel = IM_COL32(85, 85, 85, 255); // selectedSettingColor
        inline constexpr ImU32 kSetting = IM_COL32(24, 24, 24, 255);    // SettingColor
        inline constexpr ImU32 kWhite = IM_COL32(255, 255, 255, 255);
        inline constexpr ImU32 kTextOff = IM_COL32(200, 200, 200, 255);
        inline constexpr ImU32 kSettingText = IM_COL32(204, 204, 204, 255);
        inline constexpr ImU32 kProgress = IM_COL32(85, 85, 85, 255);
        inline constexpr ImU32 kDim = IM_COL32(12, 12, 12, 255);

        // ------------------------------------------------------------- state
        struct Window
        {
            ImVec2 mPos = ImVec2(-1.f, -1.f);
            bool mExtended = true;
            float mAnimation = 0.f;   // 0 = open, 1 = folded away
            ImVec2 mSize = ImVec2(minWindowWidth(), 0.f);
            int mScroll = 0;
            bool mDragging = false;
        };

        struct ModuleState
        {
            bool mExtended = true;
        };

        std::map<int, Window> gWindows;             // per category
        std::map<std::string, ModuleState> gModules; // per module name
        std::map<std::string, float> gSettingDrag;   // setting name -> 0/1

        ImVec2 gDragStart{};
        int gDraggedWindow = -1;
        bool gHasLayout = false;

        // ---------------------------------------------------------- helpers
        ClientInstance* game()
        {
            ClientInstance* result = nullptr;
            CrashGuard::run("HorionGui game pointer", [&result]() {
                ClientInstance* ci = ClientInstance::get();
                if (ci && ci->getGuiData()) result = ci;
            });
            return result;
        }

        ImVec2 screenSize()
        {
            if (ClientInstance* ci = game())
                if (auto* gui = ci->getGuiData())
                    return ImVec2(gui->mResolution.x, gui->mResolution.y);
            return ImGui::GetIO().DisplaySize;
        }

        ImVec2 mousePos() { return ImGui::GetIO().MousePos; }

        bool inRect(ImVec2 p, const ImVec4& r) { return p.x >= r.x && p.y >= r.y && p.x <= r.z && p.y <= r.w; }

        ModuleManager* modules()
        {
            if (!gFeatureManager || !gFeatureManager->mModuleManager) return nullptr;
            return gFeatureManager->mModuleManager.get();
        }

        ImFont* uiFont()
        {
            ImFont* font = FontHelper::getFont(false, false, true);
            if (!font) font = FontHelper::getFont(false, false, false);
            if (!font) font = ImGui::GetFont();
            if (font) ImGui::SetCurrentFont(font);
            return font;
        }

        float textWidth(ImFont* font, const std::string& text)
        {
            if (!font || text.empty()) return 0.f;
            return font->CalcTextSizeA(textScale(), FLT_MAX, 0.f, text.c_str()).x;
        }

        void text(ImDrawList* dl, ImFont* font, ImVec2 pos, ImU32 col, const std::string& value)
        {
            if (!font || value.empty()) return;
            dl->AddText(font, textScale(), pos, col, value.c_str());
        }

        // Horion's GuiUtils::drawCrossLine: a plus when open, a minus when closed.
        void cross(ImDrawList* dl, ImVec2 centre, ImU32 col, bool plus)
        {
            dl->AddLine(ImVec2(centre.x - crossSize() * 0.5f, centre.y), ImVec2(centre.x + crossSize() * 0.5f, centre.y),
                        col, kCrossWidth);
            if (plus)
                dl->AddLine(ImVec2(centre.x, centre.y - crossSize() * 0.5f),
                            ImVec2(centre.x, centre.y + crossSize() * 0.5f), col, kCrossWidth);
        }

        std::string capitalise(std::string value)
        {
            if (!value.empty()) value[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(value[0])));
            return value;
        }

        std::string trimNumber(float value, int decimals = 2)
        {
            char buffer[32];
            snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
            std::string out(buffer);
            while (out.size() > 2 && out.back() == '0') out.pop_back();
            if (!out.empty() && out.back() == '.') out.pop_back();
            return out;
        }

        int categoryIndex(const Module& mod) { return static_cast<int>(mod.mCategory); }
        int categoryCount() { return static_cast<int>(ModuleCategoryNames.size()); }

        std::vector<Module*> categoryModules(int category)
        {
            std::vector<Module*> out;
            auto* mm = modules();
            if (!mm) return out;
            for (auto& mod : mm->getModules())
            {
                if (!mod || mod->mHidden) continue;
                if (static_cast<int>(mod->mCategory) != category) continue;
                out.push_back(mod.get());
            }
            // Horion lists the modules of a category in registration order, which
            // is what this vector already is; the sort keeps it stable if the
            // manager ever reorders.
            return out;
        }

        Window& windowFor(int category)
        {
            auto& window = gWindows[category];
            if (window.mPos.x < 0.f)
            {
                window.mPos.y = 4.f;
                const float screenW = screenSize().x;
                // Horion: windowSize.x / 7 * index, the first one at x = 10
                window.mPos.x = category == 0 ? 10.f : screenW / 7.f * static_cast<float>(category);
            }
            return window;
        }

        ModuleState& moduleState(const std::string& name) { return gModules[name]; }

        // Settings worth showing: Horion hides "enabled" and "keybind", this
        // interface adds "Visible" to the same idea.
        bool showSetting(const Setting* setting)
        {
            if (!setting) return false;
            if (setting->mName == "Visible") return false;
            return true;
        }

        // ---------------------------------------------------------- settings
        struct SettingResult
        {
            float mHeight = 0.f;
            bool mOverflow = false;
        };

        // One settings row, drawn the way Horion draws it.
        SettingResult drawSetting(ImDrawList* dl, ImFont* font, Module* mod, Setting* setting, float x, float y,
                                  float xEnd, float cutoff, bool animated)
        {
            SettingResult result{};
            const ImVec2 mouse = mousePos();
            const ImVec4 row(x, y, xEnd, y + rowH());
            const bool rowHovered = !animated && inRect(mouse, row);
            const bool clicked = ImGui::IsMouseClicked(0);
            const bool rightClicked = ImGui::IsMouseClicked(1);

            switch (setting->mType)
            {
            case SettingType::Bool:
            {
                auto* value = reinterpret_cast<BoolSetting*>(setting);
                result.mHeight = rowH();

                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w), kBackground);

                const ImVec4 box(x + padX() * 2.f, y + padY() + 1.f, x + padX() * 2.f + textH() - 2.f,
                                 y + padY() + textH() - 1.f);
                const bool boxHovered = !animated && inRect(mouse, ImVec4(box.x - 2.f, box.y - 2.f, xEnd, box.w + 2.f));

                dl->AddRect(ImVec2(box.x, box.y), ImVec2(box.z, box.w), kWhite, 0.f, 0, boxHovered ? 1.2f : 0.8f);

                if (value->mValue)
                {
                    // Horion fills a ticked box with an X
                    dl->AddLine(ImVec2(box.x + 1.f, box.y + 1.f), ImVec2(box.z - 1.f, box.w - 1.f), kProgress, 0.8f);
                    dl->AddLine(ImVec2(box.z - 1.f, box.y + 1.f), ImVec2(box.x + 1.f, box.w - 1.f), kProgress, 0.8f);
                }

                if (boxHovered && clicked && ImGui::IsMouseDown(0)) value->mValue = !value->mValue;

                const std::string label = capitalise(setting->mName);
                text(dl, font, ImVec2(x + padX() + textH() + padX() * 2.f, y + padY()),
                     boxHovered ? kWhite : kSettingText, label);
                return result;
            }
            case SettingType::Number:
            {
                auto* value = reinterpret_cast<NumberSetting*>(setting);

                // "Name:" on its own line, then the slider underneath
                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w + textH()), kBackground);
                result.mHeight = rowH() + textH();

                text(dl, font, ImVec2(x + padX() + 5.f, y + padY()), kWhite, capitalise(setting->mName) + ":");

                const ImVec4 slider(x + padX() + 5.f, y + textH() + padY(), xEnd - padX(),
                                    y + textH() + padY() + textH() * 0.55f);
                dl->AddRect(ImVec2(slider.x, slider.y), ImVec2(slider.z, slider.w), kWhite, 0.f, 0, 0.8f);

                const float range = value->mMax - value->mMin;
                float t = range <= 0.f ? 0.f : (value->mValue - value->mMin) / range;
                t = std::clamp(t, 0.f, 1.f);

                const ImVec4 fill(slider.x, slider.y, slider.x + (slider.z - slider.x) * t, slider.w);
                const bool focused = !animated && inRect(mouse, row);
                dl->AddRectFilled(ImVec2(fill.x, fill.y), ImVec2(fill.z, fill.w), kProgress, 0.f,
                                  0);

                // the value sits in the middle of the bar, Horion prints it there
                const std::string shown = trimNumber(value->mValue);
                const float width = textWidth(font, shown);
                text(dl, font, ImVec2(slider.x + (slider.z - slider.x) * 0.5f - width * 0.5f, slider.y - textH() * 0.05f),
                     kWhite, shown);

                // drag logic, exactly Horion's
                const bool dragging = gSettingDrag[mod->mName + "." + setting->mName] > 0.5f;
                if (dragging)
                {
                    if (ImGui::IsMouseDown(0))
                    {
                        float nt = (mouse.x - slider.x) / std::max(1.f, slider.z - slider.x);
                        nt = std::clamp(nt, 0.f, 1.f);
                        float next = value->mMin + range * nt;
                        if (value->mStep > 0.f) next = std::round(next / value->mStep) * value->mStep;
                        value->mValue = std::clamp(next, value->mMin, value->mMax);
                    }
                    else
                    {
                        gSettingDrag[mod->mName + "." + setting->mName] = 0.f;
                    }
                }
                else if (focused && clicked && !rightClicked)
                {
                    gSettingDrag[mod->mName + "." + setting->mName] = 1.f;
                }
                return result;
            }
            case SettingType::Enum:
            {
                auto* value = reinterpret_cast<EnumSetting*>(setting);
                const int count = static_cast<int>(value->mValues.size());
                const int index = count <= 0 ? -1 : std::clamp(value->mValue, 0, count - 1);
                const std::string label = capitalise(setting->mName) + ":";

                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w), rowHovered ? kSelected : kBackground);
                text(dl, font, ImVec2(x + padX() + 5.f, y + padY()), kWhite, label);
                cross(dl, ImVec2(xEnd - crossSize() * 0.5f - 1.f, y + padY() + textH() * 0.5f), kWhite,
                      !setting->enumExtended);

                if (rowHovered && rightClicked) setting->enumExtended = !setting->enumExtended;

                result.mHeight = rowH();

                if (setting->enumExtended)
                {
                    for (int i = 0; i < count; ++i)
                    {
                        const ImVec4 option(x + padX() + 5.f, y + result.mHeight, xEnd - padX(),
                                            y + result.mHeight + rowH());
                        const bool selected = i == index;
                        const bool hovered = !animated && inRect(mouse, option);
                        dl->AddRectFilled(ImVec2(row.x, option.y), ImVec2(row.z, option.w), kBackground);
                        dl->AddRectFilled(ImVec2(option.x, option.y), ImVec2(option.z, option.w),
                                          (selected || hovered) ? kSettingSel : kSetting);
                        text(dl, font, ImVec2(option.x, option.y + padY()), kWhite,
                             capitalise(value->mValues[i]));
                        if (hovered && clicked && ImGui::IsMouseDown(0))
                        {
                            value->mValue = i;
                            setting->enumExtended = false;
                        }
                        result.mHeight += rowH();
                    }
                }
                else
                {
                    if (index >= 0)
                        text(dl, font, ImVec2(xEnd - padRight() - textWidth(font, value->mValues[index]),
                                              y + padY()),
                             kSettingText, value->mValues[index]);
                }
                return result;
            }
            case SettingType::Color:
            {
                auto* value = reinterpret_cast<ColorSetting*>(setting);
                result.mHeight = rowH();
                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w), kBackground);
                text(dl, font, ImVec2(x + padX() + 5.f, y + padY()), kWhite, capitalise(setting->mName) + ":");

                const ImVec4 swatch(xEnd - padX() - textH(), y + padY(), xEnd - padX(),
                                    y + padY() + textH());
                dl->AddRectFilled(ImVec2(swatch.x, swatch.y), ImVec2(swatch.z, swatch.w),
                                  IM_COL32(static_cast<int>(value->mValue[0] * 255.f), static_cast<int>(value->mValue[1] * 255.f),
                                           static_cast<int>(value->mValue[2] * 255.f), 255));
                dl->AddRect(ImVec2(swatch.x, swatch.y), ImVec2(swatch.z, swatch.w), kWhite);
                return result;
            }
            case SettingType::String:
            {
                auto* value = reinterpret_cast<StringSetting*>(setting);
                result.mHeight = rowH();
                dl->AddRectFilled(ImVec2(row.x, row.y), ImVec2(row.z, row.w), kBackground);
                text(dl, font, ImVec2(x + padX() + 5.f, y + padY()), kWhite, capitalise(setting->mName) + ":");

                const ImVec4 field(x + padX() + 5.f, y + padY() + textH() * 0.2f, xEnd - padX(),
                                   y + rowH() - padY());
                dl->AddRectFilled(ImVec2(field.x, field.y), ImVec2(field.z, field.w), kDim);
                dl->AddRect(ImVec2(field.x, field.y), ImVec2(field.z, field.w), kBright);
                text(dl, font, ImVec2(field.x + 2.f, field.y + 1.f), kSettingText,
                     value->mValue.empty() ? "<empty>" : value->mValue);
                return result;
            }
            }
            return result;
        }

        // ------------------------------------------------------------- modules
        struct ModuleResult
        {
            float mHeight = 0.f;
            bool mOverflow = false;
        };

        bool anySettingExpanded(Module* mod)
        {
            if (!mod) return false;
            for (auto* setting : mod->mSettings)
            {
                if (!setting || !showSetting(setting)) continue;
                if (setting->mType == SettingType::Enum && setting->enumExtended) return true;
            }
            return false;
        }

        ModuleResult drawModule(ImDrawList* dl, ImFont* font, Module* mod, float x, float y, float windowWidth,
                                float xEnd, float cutoff, bool animated)
        {
            ModuleResult result{};
            const ImVec2 mouse = mousePos();
            const bool hovered = !animated && inRect(mouse, ImVec4(x, y, xEnd, y + rowH()));
            const bool clicked = ImGui::IsMouseClicked(0);
            const bool rightClicked = ImGui::IsMouseClicked(1);

            // Horion: a hovered row is selectedModuleColor, an enabled row is
            // enabledModuleColor, the rest is moduleColor
            const ImU32 background = hovered ? kSelected : (mod->mEnabled ? kEnabled : kBackground);
            dl->AddRectFilled(ImVec2(x, y), ImVec2(xEnd, y + rowH()), background);

            text(dl, font, ImVec2(x + padX(), y + padY()), mod->mEnabled ? kWhite : kTextOff, mod->mName);

            // the keybind, right aligned before the cross, like Horion's column
            if (mod->mKey != 0)
            {
                const std::string bind = "[" + std::to_string(mod->mKey) + "]";
                const float width = textWidth(font, bind);
                text(dl, font, ImVec2(xEnd - padRight() - width, y + padY()), kBright, bind);
            }

            auto& state = moduleState(mod->mName);

            // Horion only draws the cross for modules with more than two settings
            const bool hasSettings = mod->mSettings.size() > 2;

            if (hasSettings)
            {
                cross(dl, ImVec2(xEnd - crossSize() * 0.5f - 1.f, y + padY() + textH() * 0.5f), kWhite, !state.mExtended);
                if (hovered && rightClicked && !animated) state.mExtended = !state.mExtended;
            }

            if (hovered && !animated)
            {
                // tooltip, bottom left, exactly like Horion's renderTooltip
                if (!mod->mDescription.empty())
                {
                    const ImVec2 screen = screenSize();
                    const float width = textWidth(font, mod->mDescription);
                    const ImVec4 tip(5.f - 2.f, screen.y - 15.f - 2.f, 5.f + padX() * 2.f + width + 2.f,
                                     screen.y - 15.f + textH() + 2.f);
                    dl->AddRectFilled(ImVec2(tip.x, tip.y), ImVec2(tip.z, tip.w), kBackground);
                    dl->AddRect(ImVec2(tip.x, tip.y), ImVec2(tip.z, tip.w), kBright);
                    text(dl, font, ImVec2(5.f + padX(), screen.y - 15.f), kWhite, mod->mDescription);
                }

                if (clicked)
                {
                    mod->toggle();
                    if (ClientInstance* ci = game())
                        CrashGuard::run("HorionGui click sound", [ci, mod]() {
                            ci->playUi("random.click", 0.6f, mod->mWantedState ? 1.6f : 1.1f);
                        });
                }
            }

            result.mHeight = rowH();

            if (!hasSettings) return result;

            if (state.mExtended || animated)
            {
                dl->AddRectFilled(ImVec2(x, y + rowH()), ImVec2(xEnd, y + rowH()), kBackground);
                result.mHeight += rowH();

                if (state.mExtended)
                {
                    const float startY = y + result.mHeight;
                    for (auto* setting : mod->mSettings)
                    {
                        if (!showSetting(setting)) continue;
                        if (y + result.mHeight - y > cutoff) return result;

                        auto sub = drawSetting(dl, font, mod, setting, x, y + result.mHeight, xEnd, cutoff, animated);
                        result.mHeight += sub.mHeight;
                        if (sub.mOverflow) return result;
                    }

                    // Horion draws a thin line down the left of an open settings
                    // block so it is clear where the block ends
                    const float endY = y + result.mHeight;
                    if (endY - startY > textH() + 1.f)
                        dl->AddLine(ImVec2(x + 2.f, startY - padY()), ImVec2(x + 2.f, endY + padY()), kWhite,
                                    0.5f);
                }
            }

            return result;
        }

        // ------------------------------------------------------------ category
        struct CategoryResult
        {
            ImVec2 mSize = ImVec2(minWindowWidth(), 0.f);
            ImVec4 mRect{};
        };

        CategoryResult drawCategory(ImDrawList* dl, ImFont* font, int category, bool animated, float cutoff)
        {
            CategoryResult result{};
            auto& window = windowFor(category);
            const auto list = categoryModules(category);
            const std::string name = ModuleCategoryNames[category];

            // the width is the longest module name plus Horion's right padding
            float width = minWindowWidth();
            for (auto* mod : list)
            {
                if (!mod) continue;
                width = std::max(width, textWidth(font, mod->mName) + padX() * 2.f + 40.f);
            }
            window.mSize.x = width;

            const float x = window.mPos.x;
            const float headerY = window.mPos.y;
            const float xEnd = x + window.mSize.x + padRight();
            const ImVec2 mouse = mousePos();

            const bool rightClicked = ImGui::IsMouseClicked(1);
            const bool leftDown = ImGui::IsMouseDown(0);

            // the fold animation, Horion's 0.85 decay
            if (window.mAnimation > 0.f || !window.mExtended)
            {
                if (window.mExtended)
                {
                    window.mAnimation *= 0.85f;
                    if (window.mAnimation < 0.001f) window.mAnimation = 0.f;
                }
                else
                {
                    window.mAnimation = 1.f - ((1.f - window.mAnimation) * 0.85f);
                    if (1.f - window.mAnimation < 0.001f) window.mAnimation = 1.f;
                }
            }

            float y = headerY + rowH();
            bool overflowing = false;

            if (window.mExtended || window.mAnimation < 1.f)
            {
                if (window.mAnimation > 0.f)
                    y -= window.mAnimation * static_cast<float>(list.size()) * rowH();

                int index = 0;
                for (auto* mod : list)
                {
                    if (!mod) continue;
                    ++index;
                    if (index <= window.mScroll) continue;

                    if (y - window.mPos.y > cutoff) { overflowing = true; break; }

                    auto entry = drawModule(dl, font, mod, x, y, window.mSize.x, xEnd, window.mPos.y + cutoff, animated);
                    y += entry.mHeight;
                }
            }

            const float bottom = window.mExtended ? y : headerY + rowH();
            const ImVec4 panel(x - catMargin(), headerY - catMargin(), xEnd + catMargin(), bottom);

            // scrolling with the wheel, only when the list is cut off
            if (inRect(mouse, panel) && !animated)
            {
                const float wheel = ImGui::GetIO().MouseWheel;
                if (wheel > 0.f)
                {
                    window.mScroll = std::max(0, window.mScroll - 1);
                }
                else if (wheel < 0.f && overflowing)
                {
                    window.mScroll = std::min(static_cast<int>(list.size()) - 1, window.mScroll + 1);
                }
            }

            // ------------------------------------------------------------ header
            const ImVec4 header(x - catMargin(), headerY - catMargin(), xEnd + catMargin(), headerY + rowH());

            if (inRect(mouse, header) && rightClicked && !animated)
            {
                window.mExtended = !window.mExtended;
                if (!window.mExtended) window.mAnimation = 0.001f;
                for (auto& [key, state] : gModules) state.mExtended = false;
            }

            // dragging: the header is the handle
            if (window.mDragging)
            {
                if (leftDown)
                {
                    window.mPos.x += mouse.x - gDragStart.x;
                    window.mPos.y += mouse.y - gDragStart.y;
                    gDragStart = mouse;
                }
                else
                {
                    window.mDragging = false;
                    gDraggedWindow = -1;
                }
            }
            else if (inRect(mouse, header) && ImGui::IsMouseClicked(0) && gDraggedWindow < 0 && !animated)
            {
                window.mDragging = true;
                gDraggedWindow = category;
                gDragStart = mouse;
            }

            dl->AddRectFilled(ImVec2(header.x, header.y), ImVec2(header.z, header.w), kBackground);
            text(dl, font, ImVec2(x + padX(), headerY + padY()), kWhite, name);
            // Horion's bright line under the header, visible while folded
            dl->AddRectFilled(ImVec2(header.x, header.w - 1.f), ImVec2(header.z, header.w), kBright);
            cross(dl, ImVec2(xEnd - crossSize() * 0.5f - 1.f, headerY + padY() + textH() * 0.5f), kWhite,
                  !window.mExtended);

            // keep the panel on screen, Horion's "anti idiot"
            const ImVec2 screen = screenSize();
            window.mPos.x = std::max(0.f, std::min(window.mPos.x, screen.x - window.mSize.x));
            window.mPos.y = std::max(0.f, std::min(window.mPos.y, screen.y - rowH()));

            result.mSize = ImVec2(window.mSize.x, bottom - headerY);
            result.mRect = ImVec4(panel.x, panel.y, panel.z, panel.w);
            (void)gHasLayout;
            return result;
        }
    } // namespace

    int panelCount() { return categoryCount(); }

    void resetLayout()
    {
        gWindows.clear();
        gHasLayout = false;
    }

    bool onKey(int vk)
    {
        // Horion uses the number row to jump between panels
        if (vk < '1' || vk > '9') return false;
        const int index = vk - '1';
        if (index >= categoryCount()) return false;

        auto& window = windowFor(index);
        window.mExtended = true;
        window.mAnimation = 0.f;
        return true;
    }

    void onRender(float anim, float scale)
    {
        if (anim <= 0.005f) return;

        auto* mm = modules();
        ImFont* font = uiFont();
        if (!mm || !font || font->ContainerAtlas == nullptr) return;

        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        const ImVec2 screen = screenSize();
        const ImVec2 mouse = mousePos();

        gScale = scale;

        // Horion fills the whole game area with a 20% dark overlay behind the
        // panels; that is what makes the menu readable while playing
        dl->AddRectFilled(ImVec2(0.f, 0.f), screen, Theme::alpha(IM_COL32(12, 12, 12, 255), 0.20f * anim));

        const float cutoff = std::round(screen.y * kCutoff);

        // The panels are drawn in Horion's order, and the dragged one is drawn
        // last so it is never hidden behind its neighbours.
        int dragged = gDraggedWindow;
        for (int pass = 0; pass < 2; ++pass)
            for (int category = 0; category < categoryCount(); ++category)
            {
                if (pass == 0 && category == dragged) continue;
                if (pass == 1 && category != dragged) continue;

                CrashGuard::run("HorionGui category", [&]() {
                    drawCategory(dl, font, category, anim < 0.999f, cutoff);
                });
            }

        // release the drag when the button comes up anywhere on screen
        if (gDraggedWindow >= 0 && !ImGui::IsMouseDown(0))
        {
            if (gWindows.count(gDraggedWindow)) gWindows[gDraggedWindow].mDragging = false;
            gDraggedWindow = -1;
        }

        gHasLayout = true;
        (void)mouse;
    }
} // namespace HorionGui
