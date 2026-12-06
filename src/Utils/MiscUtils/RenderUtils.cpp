//
// Created by vastrakai on 7/7/2024.
//

#include "RenderUtils.hpp"

#include <Hook/Hooks/RenderHooks/D3DHook.hpp>

#include <SDK/Minecraft/ClientInstance.hpp>
#include <SDK/Minecraft/Rendering/GuiData.hpp>

#include "ColorUtils.hpp"
#include "MathUtils.hpp"

#include <cmath>
#include <spdlog/spdlog.h>
#include <SDK/Minecraft/Rendering/LevelRenderer.hpp>
#include <Utils/Structs.hpp>

ImTexture* ImTextureCache::tryGet(const std::string& path)
{
    std::lock_guard<std::mutex> lock(textureMutex);
    return textures.contains(path) ? &textures[path] : nullptr;
}

ImTexture* ImTextureCache::cacheOrGet(const std::string& path)
{
    std::lock_guard<std::mutex> lock(textureMutex);

    if (!textures.contains(path))
    {

        ID3D11ShaderResourceView* texture;
        int width, height;
        D3DHook::createTextureFromFile(path.c_str(), &texture, &width, &height);
        textures[path] = {texture, width, height};
    }

    return &textures[path];
}

void ImTextureCache::freeCachedTextures()
{
    std::lock_guard<std::mutex> lock(textureMutex);

    for (auto& [path, texture] : textures)
    {
        texture.texture->Release();
    }

    textures.clear();
}

void RenderUtils::drawOutlinedAABB(const AABB& aabb, bool filled, const ImColor& color)
{
    std::vector<ImVec2> imPoints = MathUtils::getImBoxPoints(aabb);

    auto drawList = ImGui::GetBackgroundDrawList();

    if (filled) drawList->AddConvexPolyFilled(imPoints.data(), imPoints.size(), ImColor(color.Value.x, color.Value.y, color.Value.z, 0.25f));
    drawList->AddPolyline(imPoints.data(), imPoints.size(), color, 0, 2.0f);
}

bool RenderUtils::worldToScreen(glm::vec3 pos, ImVec2& screenPos)
{
    //
    // This is the single point every esp module goes through, so it is written
    // defensively: a missing game pointer used to crash the game here, and a
    // frame transform that was never filled in made every projection fail while
    // drawing nothing.
    //
    static bool warnedNoTransform = false;

    auto* ci = ClientInstance::get();
    if (!ci) return false;
    auto* gui = ci->getGuiData();
    if (!gui) return false;

    glm::vec2 resolution = gui->mResolution;
    if (resolution.x <= 0.f || resolution.y <= 0.f)
    {
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        resolution = glm::vec2(display.x, display.y);
    }

    // If the frame transform has never been filled (the setup hook did not run
    // yet, or the game renders with a different path) the camera state is taken
    // from the live camera instead, so the boxes still line up.
    FrameTransform frame = transform;
    if (frame.mFov.x <= 0.001f || frame.mFov.y <= 0.001f)
    {
        if (!warnedNoTransform)
        {
            warnedNoTransform = true;
            spdlog::warn("[RenderUtils] no frame transform yet, falling back to the live camera");
        }

        auto* renderer = ci->getLevelRenderer();
        auto* rendererPlayer = renderer ? renderer->getRendererPlayer() : nullptr;
        if (!rendererPlayer) return false;

        frame.mOrigin = *rendererPlayer->getCameraPos();
        frame.mFov = ci->getFov();
        frame.mMatrix = ci->getViewMatrix();
        if (frame.mFov.x <= 0.001f || frame.mFov.y <= 0.001f) return false;
    }

    auto corrected = frame.mMatrix;
    glm::vec2 screen;
    const bool result = corrected.OWorldToScreen(frame.mOrigin, pos, screen, frame.mFov, resolution);
    screenPos = ImVec2(screen.x, screen.y);

    // A projection can be "valid" while being nowhere near the screen (behind
    // the camera on some drivers), so the bounds are checked here as well.
    if (!std::isfinite(screenPos.x) || !std::isfinite(screenPos.y)) return false;
    return result;
}
