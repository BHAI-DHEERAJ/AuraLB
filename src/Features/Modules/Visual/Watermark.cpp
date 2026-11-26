//
// AuraLB - Watermark
//
// Reworked visual: a rounded accent badge with a gradient brand label, a
// glowing accent bar and a sweeping shimmer, instead of the old flat
// per-character text.
//

#include "Watermark.hpp"

#include <Hook/Hooks/RenderHooks/D3DHook.hpp>
#include <Features/Modules/Visual/Interface.hpp>
#include <Features/FeatureManager.hpp>
#include <Utils/MiscUtils/ImRenderUtils.hpp>

void Watermark::onEnable()
{
    mElement->mVisible = true;
}

void Watermark::onDisable()
{
    mElement->mVisible = false;
}

void Watermark::onRenderEvent(RenderEvent& event)
{
    static float anim = 0.f;
    anim = ImRenderUtils::animateTowards(anim, mEnabled ? 1.f : 0.f, 12.f);
    anim = MathUtils::clamp(anim, 0.f, 1.f);

    if (anim < 0.01f) return;

    auto renderPosition = mElement->getPos();
    renderPosition.x = MathUtils::lerp(-200.f, renderPosition.x, ImRenderUtils::easeOutCubic(anim));
    renderPosition.y = MathUtils::lerp(-200.f, renderPosition.y, ImRenderUtils::easeOutCubic(anim));

    if (mStyle.mValue == Style::SevenDays)
    {
        static std::string filePath = "seven_days.png";
        static ID3D11ShaderResourceView* texture;
        static bool loaded = false;
        static int width, height;
        if (!loaded)
        {
            D3DHook::loadTextureFromEmbeddedResource(filePath.c_str(), &texture, &width, &height);
            loaded = true;
            width /= 10;
            height /= 10;
        }

        mElement->mSize = { width, height };

        ImVec2 centeredImgPos = ImVec2(renderPosition.x + width / 2, renderPosition.y + height / 2);

        if (mGlow.mValue)
            ImGui::GetBackgroundDrawList()->AddShadowCircle(centeredImgPos, (width / 2) * 1.05f, ImColor(1.f, 0.f, 0.f, anim), 100, ImVec2(0.f, 0.f), 0, 100);

        ImGui::GetBackgroundDrawList()->AddImage(texture, renderPosition, ImVec2(renderPosition.x + width, renderPosition.y + height));
        return;
    }

    static auto daInterface = gFeatureManager->mModuleManager->getModule<Interface>();
    if (!daInterface) return;

    auto fontSel = daInterface->mFont.as<Interface::FontType>();
    if (fontSel == Interface::FontType::ProductSans) {
        FontHelper::pushPrefFont(true, true);
    }
    else {
        FontHelper::pushPrefFont(true);
    }

    static const std::string brandText = "AuraLB";
    static const float size = 42.f;

    ImVec2 textSize = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, brandText.c_str(), nullptr);

    // Padding around the label so the badge reads as a solid object.
    const float padX = 14.f;
    const float padY = 8.f;
    const float badgeW = textSize.x + padX * 2.f;
    const float badgeH = textSize.y + padY * 2.f;

    mElement->mSize = { badgeW, badgeH };

    ImVec4 badgeRect = ImVec4(
        renderPosition.x,
        renderPosition.y,
        renderPosition.x + badgeW,
        renderPosition.y + badgeH
    );

    auto drawList = ImGui::GetBackgroundDrawList();

    // Animated accent colour, driven by the active theme.
    ImColor accent = ColorUtils::getThemedColor(0.f);
    ImColor accent2 = ColorUtils::getThemedColor(160.f);

    // Soft drop shadow under the badge.
    drawList->AddRectFilled(
        ImVec2(badgeRect.x, badgeRect.y + 2.f), ImVec2(badgeRect.z, badgeRect.w + 2.f),
        ImColor(0.f, 0.f, 0.f, 0.35f * anim), 8.f, ImDrawFlags_RoundCornersAll);

    // Badge body - vertical gradient between the two theme colours.
    ImRenderUtils::fillVerticalGradient(
        badgeRect,
        ImColor(24.f / 255.f, 24.f / 255.f, 30.f / 255.f, 0.92f * anim),
        ImColor(14.f / 255.f, 14.f / 255.f, 18.f / 255.f, 0.92f * anim),
        anim, 8.f);

    // Accent bar on the left edge that fills up as the module animates in.
    if (mGlow.mValue)
    {
        ImRenderUtils::drawGlowRectangle(
            ImVec4(badgeRect.x + 1.f, badgeRect.y + 1.f, badgeRect.x + 3.5f, badgeRect.w - 1.f),
            accent, anim * 0.9f, 2.f, 1.5f);
    }

    ImRenderUtils::drawAccentBar(
        ImVec4(badgeRect.x + 1.f, badgeRect.y + 1.f, badgeRect.x + 3.5f, badgeRect.w - 1.f),
        accent, anim, anim, 2.f);

    // Shimmer sweep across the badge.
    static float shimmerOffset = 0.f;
    shimmerOffset = std::fmod(shimmerOffset + ImGui::GetIO().DeltaTime * 0.35f, 1.f);
    if (mBold.mValue)
    {
        ImRenderUtils::drawShimmer(badgeRect, ImColor(1.f, 1.f, 1.f, 0.07f), anim, shimmerOffset, 8.f);
    }

    // Brand text with a soft glow behind it.
    ImVec2 textPos = ImVec2(
        renderPosition.x + padX,
        renderPosition.y + padY + (textSize.y - ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.f, "A").y) * 0.5f
    );

    if (mGlow.mValue)
    {
        drawList->AddShadowCircle(
            ImVec2(textPos.x + textSize.x * 0.5f, textPos.y + textSize.y * 0.5f),
            size * 0.28f,
            ImColor(accent.Value.x, accent.Value.y, accent.Value.z, anim * 0.45f),
            64, ImVec2(0.f, 0.f), 0, 16);
    }

    // Draw the label twice - once as a gradient-ish backdrop and once crisp on
    // top - so it reads cleanly over the badge.
    ImRenderUtils::drawText(textPos, brandText, ImColor(0.f, 0.f, 0.f, 0.65f * anim), size, anim, true);
    ImRenderUtils::drawText(textPos, brandText, ImColor(235.f / 255.f, 238.f / 255.f, 245.f / 255.f, anim), size, anim, false);

    // Accent underline that uses the second theme colour.
    ImVec4 underline = ImVec4(
        renderPosition.x + padX,
        badgeRect.w - 4.f,
        renderPosition.x + padX + textSize.x * anim,
        badgeRect.w - 2.5f
    );
    ImRenderUtils::fillVerticalGradient(underline, accent, accent2, anim * 0.85f, 1.5f);

    ImGui::PopFont();
}
