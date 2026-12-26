// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Types.h"

namespace xgui {

constexpr float kRadiusNone = 0.f;
constexpr float kRadiusSmall = 2.f;  // 小徽标
constexpr float kRadiusMedium = 4.f;  // 按钮、下拉
constexpr float kRadiusLarge = 8.f;  // 大按钮
constexpr float kRadiusXLarge = 12.f;  // 浮层、popover
constexpr float kRadiusCircle = 999.f;  // 由绘制时收成半高

inline float EffectiveRadius(float radius, float w, float h) {
    float limit = (std::min)(w, h) * 0.5f;
    if (w < 32.f || h < 32.f) radius = (std::min)(radius, kRadiusSmall);
    return (std::min)(radius, limit);
}

}
