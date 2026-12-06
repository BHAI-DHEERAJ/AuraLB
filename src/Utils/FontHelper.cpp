//
// Created by vastrakai on 6/29/2024.
//

#include "FontHelper.hpp"


#include "Resources.hpp"

void FontHelper::load()
{
    if (ImGui::GetFont()) return; // Already loaded
    ResourceLoader::loadResources();
}

void FontHelper::pushPrefFont(bool large, bool bold, bool mForcePSans)
{
    auto font = getFont(large, bold, mForcePSans);
    if (!font) return;
    ImGui::PushFont(font);
}

ImFont* FontHelper::getFont(bool large, bool bold, bool mForcePSans)
{
    // There is no interface module to read the preferred font from, so
    // the default font is used. Each font has a normal and a _large
    // variant, and the bold variants end with _bold.
    const std::string suffix = large ? "_large" : "";

    if (mForcePSans)
    {
        auto it = Fonts.find(bold ? "product_sans_bold" + suffix : "product_sans" + suffix);
        if (it != Fonts.end()) return it->second;
    }

    auto it = Fonts.find(bold ? "mojangles_bold" + suffix : "mojangles" + suffix);
    if (it != Fonts.end()) return it->second;

    // Fall back to any loaded font so that the GUI never renders
    // without a font at all.
    if (!Fonts.empty())
    {
        return Fonts.begin()->second;
    }

    return nullptr;
}

void FontHelper::popPrefFont()
{
    ImGui::PopFont();
}
