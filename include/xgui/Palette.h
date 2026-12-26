// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Types.h"

namespace xgui {

struct AccentPalette {
    Color rest;
    Color hover;
    Color pressed;
    Color selected;  // 列表选中的浅底
    Color subtle;  // 极浅背景（卡片/信息条）
    Color border;  // 描边
    Color disabled;
    Color onAccent;  // 压在 accent 上的文字
    Color focusRing;

    Color tints[8];  // 由深到浅的背景档
    Color shades[5];  // 由浅到深的强调档

    float restOnSurface = 0.f;
    float onAccentContrast = 0.f;
    float disabledOnSurface = 0.f;
};

AccentPalette DeriveAccent(const Color& accent, const Color& surface = Color::Hex(0xFFF3F3F3));
AccentPalette DeriveAccentDark(const Color& accent, const Color& surface = Color::Hex(0xFF202020));

float RelativeLuminance(const Color& c);
float ContrastRatio(const Color& a, const Color& b);

bool ParseColor(const char* text, Color* out);

}
