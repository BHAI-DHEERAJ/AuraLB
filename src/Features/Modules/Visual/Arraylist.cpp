//
// AuraLB - Arraylist
//
// Reworked renderer: a single pass that lays out every visible module once,
// then draws the text and the accents from that single layout. The old
// implementation walked the module list three separate times (once for
// layout, once for text, once for the bars), which made the bars drift
// out of sync with the labels.
//

#include "Arraylist.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Modules/Visual/Interface.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>

#include <limits>

namespace
{
    // A single laid out entry of the arraylist.
    struct ArraylistEntry
    {
        Module* mod = nullptr;
        std::string name;
        std::string settingDisplay;
        ImVec2 textPos{};
        ImVec2 nameSize{};
        ImVec2 settingSize{};
        ImColor color{};
        float anim = 0.f;
        bool hovered = false;
    };
}

void Arraylist::onEnable()
{
    gFeatureManager->mDispatcher->listen<RenderEvent, &Arraylist::onRenderEvent>(this);
}

void Arraylist::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &Arraylist::onRenderEvent>(this);

    for (auto& mod : gFeatureManager->mModuleManager->getModules())
    {
        mod->mArrayListAnim = 0.f;
    }
}

void Arraylist::onRenderEvent(RenderEvent& event)
{
    const bool glow = mGlow.mValue;
    const float glowStrength = mGlowStrength.mValue * 100.f;

    static auto daInterface = gFeatureManager->mModuleManager->getModule<Interface>();
    if (!daInterface) return;

    auto fontSel = daInterface->mFont.as<Interface::FontType>();
    // The "Bold Text" setting picks the bold variant of the font, which
    // makes the labels noticeably easier to read over bright terrain.
    const bool bold = mBoldText.mValue;
    if (fontSel == Interface::FontType::ProductSans) {
        FontHelper::pushPrefFont(true, bold);
    }
    else {
        FontHelper::pushPrefFont(true, bold);
    }

    static std::vector<std::shared_ptr<Module>> modules;
    if (modules.empty())
    {
        modules = gFeatureManager->mModuleManager->getModules();
    }

    const float fontSize = mFontSize.mValue;
    const float delta = ImGui::GetIO().DeltaTime;
    const ImVec2 displayRes = ImGui::GetIO().DisplaySize;
    const ImVec2 mousePos = ImGui::GetIO().MousePos;

    // --- Pass 1: build the display names and sort them longest first ---

    std::vector<ArraylistEntry> entries;
    entries.reserve(modules.size());

    for (auto& mod : modules)
    {
        if (!mod->mVisibleInArrayList.mValue) continue;
        if (mVisibility.mValue == ModuleVisibility::Bound && mod->mKey == 0) continue;

        mod->mArrayListAnim = ImRenderUtils::animateTowards(mod->mArrayListAnim, mod->mEnabled ? 1.f : 0.f, 14.f);
        mod->mArrayListAnim = MathUtils::clamp(mod->mArrayListAnim, 0.f, 1.f);
        if (mod->mArrayListAnim < 0.01f) continue;

        ArraylistEntry entry;
        entry.mod = mod.get();
        entry.name = mod->getName();
        entry.anim = mod->mArrayListAnim;

        if (mRenderMode.mValue)
        {
            entry.settingDisplay = mod->getSettingDisplayText();
            if (!entry.settingDisplay.empty())
            {
                entry.settingDisplay = " " + entry.settingDisplay;
            }
        }

        entry.nameSize = ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0, entry.name.c_str());
        if (!entry.settingDisplay.empty())
        {
            entry.settingSize = ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0, entry.settingDisplay.c_str());
        }

        entries.push_back(std::move(entry));
    }

    if (entries.empty())
    {
        ImGui::PopFont();
        return;
    }

    std::ranges::sort(entries, [&](const ArraylistEntry& a, const ArraylistEntry& b) {
        return (a.nameSize.x + a.settingSize.x) > (b.nameSize.x + b.settingSize.x);
    });

    // --- Pass 2: lay the entries out from top to bottom ---

    const float rightMargin = 10.f;
    const float topMargin = 6.f;

    float currentY = topMargin;
    for (auto& entry : entries)
    {
        const float totalWidth = entry.nameSize.x + entry.settingSize.x;

        // Slide in from the right, but also fade - the eased position uses the
        // same animation value so the label never detaches from its accent.
        const float eased = ImRenderUtils::easeOutCubic(entry.anim);
        const float targetX = displayRes.x - rightMargin - totalWidth;
        const float startX = displayRes.x + 14.f;

        entry.textPos.x = MathUtils::lerp(startX, targetX, eased);
        entry.textPos.y = currentY;

        // Hover feedback: lift the row slightly and brighten it.
        entry.hovered = mousePos.x >= entry.textPos.x &&
                        mousePos.x <= entry.textPos.x + totalWidth &&
                        mousePos.y >= entry.textPos.y &&
                        mousePos.y <= entry.textPos.y + entry.nameSize.y;

        if (entry.hovered)
        {
            entry.textPos.x -= 4.f * eased;
        }

        currentY += entry.nameSize.y * entry.anim;
    }

    // --- Pass 3: draw ---

    auto drawList = ImGui::GetForegroundDrawList();

    for (auto& entry : entries)
    {
        const float totalWidth = entry.nameSize.x + entry.settingSize.x;

        // The theme colour is derived from the row's vertical position so
        // consecutive rows get distinct colours, exactly like before.
        entry.color = ColorUtils::getThemedColor(entry.textPos.y * 2.f);

        ImColor color = entry.color;
        if (entry.hovered)
        {
            color = ImColor::Lerp(color, ImColor(255, 255, 255, 255), 0.25f);
        }

        const float alpha = entry.anim;

        // Background plate behind the label.
        ImVec4 rect = ImVec4(
            entry.textPos.x - 4.f,
            entry.textPos.y - 2.f,
            entry.textPos.x + totalWidth + 4.f,
            entry.textPos.y + entry.nameSize.y + 2.f
        );

        ImRenderUtils::addBlur(rect, mBlurStrength.mValue, 0, ImGui::GetBackgroundDrawList(), true);

        if (mBackground.mValue == BackgroundStyle::Shadow || mBackground.mValue == BackgroundStyle::Both)
        {
            drawList->AddShadowRect(
                ImVec2(rect.x, rect.y), ImVec2(rect.z, rect.w),
                ImColor(0.f, 0.f, 0.f, mBackgroundOpacity.mValue * alpha),
                200.f, ImVec2(0.f, 0.f), 0, 8);
        }

        if (mBackground.mValue == BackgroundStyle::Opacity || mBackground.mValue == BackgroundStyle::Both)
        {
            ImRenderUtils::fillVerticalGradient(
                rect,
                ImColor(20.f / 255.f, 20.f / 255.f, 24.f / 255.f, 0.55f * alpha),
                ImColor(12.f / 255.f, 12.f / 255.f, 15.f / 255.f, 0.55f * alpha),
                alpha, 5.f, drawList);
        }

        // The accent that identifies the row - a glowing bar that grows with
        // the module's own animation.
        if (mDisplay.mValue == Display::Bar || mDisplay.mValue == Display::Split)
        {
            ImVec4 bar = ImVec4(
                rect.z - 2.f,
                rect.y + 2.f,
                rect.z + 1.f,
                rect.w - 2.f
            );

            if (glow)
            {
                ImRenderUtils::drawGlowRectangle(bar, color, 0.75f * alpha, 2.f, 1.5f, drawList);
            }

            ImRenderUtils::drawAccentBar(bar, color, alpha, entry.anim, 2.f, drawList);
        }

        // Text glow.
        if (glow && mDisplay.mValue != Display::Bar && mDisplay.mValue != Display::Split)
        {
            drawList->AddShadowRect(
                ImVec2(entry.textPos.x, entry.textPos.y),
                ImVec2(entry.textPos.x + totalWidth, entry.textPos.y + entry.nameSize.y),
                ImColor(color.Value.x, color.Value.y, color.Value.z, 0.6f * alpha),
                glowStrength * alpha, ImVec2(0.f, 0.f), 0, 8);
        }

        // The label itself, with a subtle drop shadow for readability.
        drawList->AddText(
            ImGui::GetFont(), fontSize,
            ImVec2(entry.textPos.x + 1.f, entry.textPos.y + 1.f),
            ImColor(0.f, 0.f, 0.f, 0.55f * alpha),
            entry.name.c_str());

        drawList->AddText(ImGui::GetFont(), fontSize, entry.textPos, color, entry.name.c_str());

        if (!entry.settingDisplay.empty())
        {
            ImVec2 settingPos = ImVec2(entry.textPos.x + entry.nameSize.x, entry.textPos.y);
            drawList->AddText(
                ImGui::GetFont(), fontSize,
                ImVec2(settingPos.x + 1.f, settingPos.y + 1.f),
                ImColor(0.f, 0.f, 0.f, 0.55f * alpha),
                entry.settingDisplay.c_str());

            drawList->AddText(
                ImGui::GetFont(), fontSize,
                settingPos,
                ImColor(200.f / 255.f, 204.f / 255.f, 214.f / 255.f, alpha),
                entry.settingDisplay.c_str());
        }

        // Hover plate + click to toggle.
        if (entry.hovered)
        {
            drawList->AddRectFilled(
                ImVec2(rect.x, rect.y), ImVec2(rect.z, rect.w),
                ImColor(1.f, 1.f, 1.f, 0.07f));

            if (ImGui::IsMouseClicked(0) && entry.mod)
            {
                entry.mod->toggle();
            }
        }
    }

    // --- Pass 4: the outline that wraps the whole list ---

    if (mDisplay.mValue == Display::Outline && entries.size() > 0)
    {
        // The outline wraps around the list, so it needs the leftmost edge of
        // every row as well as the top and bottom of the whole block.
        float leftMost = std::numeric_limits<float>::max();
        float topMost = std::numeric_limits<float>::max();
        float bottomMost = 0.f;
        float rightMost = 0.f;

        for (const auto& entry : entries)
        {
            const float totalWidth = entry.nameSize.x + entry.settingSize.x;
            leftMost = std::min(leftMost, entry.textPos.x - 4.f);
            topMost = std::min(topMost, entry.textPos.y - 2.f);
            bottomMost = std::max(bottomMost, entry.textPos.y + entry.nameSize.y + 2.f);
            rightMost = std::max(rightMost, entry.textPos.x + totalWidth + 4.f);
        }

        // Only the last row reaches the right edge, so the outline is drawn
        // as a rounded frame around the whole block.
        ImVec4 outline = ImVec4(leftMost, topMost, rightMost, bottomMost);
        ImColor outlineColor = ColorUtils::getThemedColor(topMost * 2.f);

        if (glow)
        {
            ImRenderUtils::drawGlowRectangle(outline, outlineColor, 0.5f, 6.f, 1.5f, drawList);
        }

        drawList->AddRect(
            ImVec2(outline.x, outline.y), ImVec2(outline.z, outline.w),
            ImColor(outlineColor.Value.x, outlineColor.Value.y, outlineColor.Value.z, 0.9f),
            6.f, ImDrawFlags_RoundCornersAll, 2.f);
    }

    ImGui::PopFont();
}
