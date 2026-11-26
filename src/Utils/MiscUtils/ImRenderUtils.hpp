#pragma once
#include <string>
#include <Features/Events/MouseEvent.hpp>
#include <Features/Modules/Setting.hpp>
//
// Created by vastrakai on 6/29/2024.
//

struct ImVec4;



class ImRenderUtils
{
public:
	static void addBlur(const ImVec4& pos, float strength, float radius = 0.f, ImDrawList* list = ImGui::GetBackgroundDrawList(), bool optimized = false);
	static void drawText(ImVec2 pos, const std::string& textStr, const ImColor& color, float textSize, float alpha, bool shadow = false, int index = 0, ImDrawList* d = ImGui::GetBackgroundDrawList());
	static void drawShadowText(ImDrawList* drawList, const std::string& text, ImVec2 pos, ImColor color, float fontSize, bool specializedMultiplier = false);
	static void fillRectangle(ImVec4 pos, const ImColor& color, float alpha, float radius = 0.f, ImDrawList* list = ImGui::GetBackgroundDrawList(), ImDrawFlags flags = 0);
	static void fillShadowRectangle(ImVec4 pos, const ImColor& color, float alpha, float thickness, ImDrawFlags flags, float radius = 0.f, ImDrawList* list = ImGui::GetBackgroundDrawList());
	static void fillShadowCircle(ImVec2 pos, float radius, const ImColor& color, float alpha, float thickness, ImDrawFlags flags, float segments = 12.f);
	static void drawRoundRect(ImVec4 pos, const ImDrawFlags& flags, float radius, const ImColor& color, float alpha, float lineWidth);
	static void fillGradientOpaqueRectangle(ImVec4 pos, const ImColor& firstColor, const ImColor& secondColor, float firstAlpha, float secondAlpha);
	static void fillRoundedGradientRectangle(ImVec4 pos, const ImColor& firstColor, const ImColor& secondColor, float radius, float firstAlpha, float secondAlpha, ImDrawFlags flags = 0);
	static void drawCheckMark(ImVec2 pos, float size, const ImColor& color, float alpha, float thickness = 2.0f);
	static void fillCircle(ImVec2 center, float radius, const ImColor& color, float alpha, int segments);
	static void drawColorPicker(ImVec4& color, ImVec4 canvas_pos);
	static ImVec2 getScreenSize();
	static bool isFullScreen();
	static float getTextHeightStr(std::string* textStr, float textSize);
	static float getTextWidth(std::string* textStr, float textSize);
	static float getTextHeight(float textSize);
	static float getDeltaTime();
	static ImVec2 getMousePos();
	static bool isMouseOver(ImVec4(pos));
	static bool isPointInRect(ImVec2 point, ImVec2 rectMin, ImVec2 rectMax);

	// --- AuraLB modern render helpers ---

	// Draws a rectangle with a soft outer glow, used for accent frames.
	static void drawGlowRectangle(const ImVec4& pos, const ImColor& color, float alpha, float radius = 6.f, float thickness = 2.f, ImDrawList* list = ImGui::GetBackgroundDrawList());

	// Fills a rectangle with a vertical two color gradient and rounded corners.
	static void fillVerticalGradient(const ImVec4& pos, const ImColor& topColor, const ImColor& bottomColor, float alpha = 1.f, float radius = 0.f, ImDrawList* list = ImGui::GetBackgroundDrawList());

	// Draws an animated accent bar (the sliding highlight used on enabled modules).
	static void drawAccentBar(const ImVec4& pos, const ImColor& color, float alpha, float fillPercentage, float radius = 3.f, ImDrawList* list = ImGui::GetBackgroundDrawList());

	// Draws a shimmering diagonal highlight that sweeps across a rectangle.
	static void drawShimmer(const ImVec4& pos, const ImColor& color, float alpha, float offset, float radius = 6.f, ImDrawList* list = ImGui::GetBackgroundDrawList());

	// Smoothly animates a value towards a target, frame rate independent.
	static float animateTowards(float current, float target, float speed);

	// Smooth easing helpers used by the AuraLB interface animations.
	static float easeOutCubic(float t);
	static float easeOutBack(float t);
	static float easeInOutSine(float t);
};
