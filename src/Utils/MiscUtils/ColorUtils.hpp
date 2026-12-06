#pragma once
//
// Created by vastrakai on 7/1/2024.
//

#include <chrono>

#define NOW std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now().time_since_epoch()).count()

class ColorUtils {
public:
    static ImColor Rainbow(float seconds, float saturation, float brightness, int index);
    static ImColor LerpColors(float seconds, float index, std::vector<ImColor> colors, uint64_t ms = 0);
    static ImColor getThemedColor(float index, uint64_t ms = 0);

    // Blend two packed colours; used by the esp and the radar for their tints.
    static ImU32 lerpColor(ImU32 a, ImU32 b, float t)
    {
        if (t <= 0.f) return a;
        if (t >= 1.f) return b;
        const auto channel = [&](int shift) {
            const int av = (a >> shift) & 0xFF, bv = (b >> shift) & 0xFF;
            return static_cast<int>(av + (bv - av) * t) & 0xFF;
        };
        return IM_COL32(channel(IM_COL32_R_SHIFT), channel(IM_COL32_G_SHIFT), channel(IM_COL32_B_SHIFT),
                        channel(IM_COL32_A_SHIFT));
    }
    static std::string removeColorCodes(const std::string& text);
};