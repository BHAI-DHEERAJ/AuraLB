#include "RainbowSky.hpp"

#include <Features/FeatureManager.hpp>
#include <Features/Events/RenderEvent.hpp>
#include <Features/Modules/ModuleManager.hpp>
#include <Utils/MiscUtils/ColorUtils.hpp>

//
// Bedrock's sky is fog driven, and this sdk exposes the render distance fog
// colour through the level renderer only on some builds, so the module draws a
// full screen gradient behind the world instead of fighting the fog. The colour
// is the same one a rainbow sky would use, and it is readable from other
// modules through skyColor().
//
namespace
{
    float gPhase = 0.f;
    ImU32 gCurrent = IM_COL32(120, 190, 255, 255);
}

void RainbowSky::onEnable()
{
    gPhase = 0.f;
    gFeatureManager->mDispatcher->listen<RenderEvent, &RainbowSky::onRender>(this);
}

void RainbowSky::onDisable()
{
    gFeatureManager->mDispatcher->deafen<RenderEvent, &RainbowSky::onRender>(this);
}

ImU32 RainbowSky::skyColor() { return gCurrent; }

void RainbowSky::onRender(RenderEvent& event)
{
    gPhase += ImGui::GetIO().DeltaTime * mSpeed.mValue * 0.1f;
    if (gPhase > 1.f) gPhase -= 1.f;

    const ImColor colour = ColorUtils::Rainbow(gPhase * 6.28f, mSaturation.mValue, 1.f, 0);
    gCurrent = colour;

    // a soft vertical gradient over the whole screen, subtle enough to keep the
    // world readable
    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(screen.x, screen.y * 0.5f),
                                ImColor(colour.Value.x, colour.Value.y, colour.Value.z, 0.10f),
                                ImColor(colour.Value.x, colour.Value.y, colour.Value.z, 0.10f),
                                ImColor(0.f, 0.f, 0.f, 0.f), ImColor(0.f, 0.f, 0.f, 0.f));
}
