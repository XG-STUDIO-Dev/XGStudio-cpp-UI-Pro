// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Elevation.h"

#include <cmath>

namespace xgui {

namespace {
constexpr float kKeySigma = 1.f;
}

float SurfaceLuminance(const Color& c) {
    return 255.f * (0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b);
}

float ShadowOpacityKey(float luminance) {
    // 规范原文：shadow1 = Round(42 - 0.116 * L)，L 取 0..255，结果单位是 %
    return Clampf(std::round(42.f - 0.116f * luminance) / 100.f, 0.04f, 0.60f);
}

float ShadowOpacityAmbient(float luminance) {
    return Clampf(std::round(34.f - 0.09f * luminance) / 100.f, 0.04f, 0.60f);
}

ShadowSpec Elevation(float n, bool dark) {
    bool high = n >= 28.f;

    float keyAlpha = dark ? 0.28f : (high ? 0.24f : 0.14f);
    float ambAlpha = high ? 0.20f : 0.14f;

    ShadowSpec s;
    s.count = 2;
    s.layers[0] = ShadowLayer{ kKeySigma, 0.f, 0.f, Color::Black(keyAlpha) };
    s.layers[1] = ShadowLayer{ n * 0.5f, 0.f, n * 0.5f, Color::Black(ambAlpha) };
    return s;
}

ShadowSpec ElevationOnSurface(float n, const Color& surface, bool dark) {
    bool high = n >= 28.f;
    if (dark) {
        ShadowSpec s;
        s.count = 2;
        s.layers[0] = ShadowLayer{ kKeySigma, 0.f, 0.f, Color::Black(0.28f) };
        s.layers[1] = ShadowLayer{ n * 0.5f, 0.f, n * 0.5f, Color::Black(high ? 0.20f : 0.14f) };
        return s;
    }
    float lum = SurfaceLuminance(surface);
    float keyAlpha = ShadowOpacityKey(lum);
    float ambAlpha = ShadowOpacityAmbient(lum) * 0.82f;

    ShadowSpec s;
    s.count = 2;
    s.layers[0] = ShadowLayer{ kKeySigma, 0.f, 0.f, Color::Black(keyAlpha) };
    s.layers[1] = ShadowLayer{ n * 0.5f, 0.f, n * 0.5f, Color::Black(ambAlpha) };
    return s;
}

}
