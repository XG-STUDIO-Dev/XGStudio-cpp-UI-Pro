// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Types.h"

#include <cstdint>

namespace xgui {

enum class MaterialKind : uint8_t {
    Solid,  // 纯色，不参与合成，只用作降级
    Mica,  // 壁纸色调做窗口底，静态烘焙
    MicaAlt,  // Mica 的选项卡变体，壁纸色更明显
    Acrylic,  // 实时 backdrop 模糊，控件级
};

struct MaterialSpec {
    MaterialKind kind = MaterialKind::Solid;

    Color tint = Color::White();
    float tintOpacity = 0.f;

    // 底图先去饱和再染色。Win11 的 Mica 只剩一点点壁纸色调，靠的就是这一步：
    // 1 = 原样，0 = 全灰。Acrylic 更接近"模糊玻璃"，可以给高一点。
    float saturation = 1.f;
    float lumScale = 1.f;
    float lumOffset = 0.f;

    float blurSigma = 0.f;
    float noiseOpacity = 0.02f;

    // 降级用：模糊不可得时直接铺这个颜色
    Color fallback = Color::White();

    float bakeWidth = 640.f;
};

inline uint32_t MaterialKeyHash(const MaterialSpec& s) {
    auto q = [](float v) { return (uint32_t)(Clampf(v, 0.f, 8.f) * 1000.f + 0.5f); };
    uint32_t h = (uint32_t)s.kind;
    h = h * 1000003u + q(s.tintOpacity);
    h = h * 1000003u + q(s.blurSigma);
    h = h * 1000003u + q(s.noiseOpacity);
    h = h * 1000003u + q(s.saturation);
    h = h * 1000003u + q(s.lumScale);
    h = h * 1000003u + q(s.lumOffset);
    h = h * 1000003u + s.tint.Key();
    h = h * 1000003u + s.fallback.Key();
    h = h * 1000003u + (uint32_t)(s.bakeWidth + 0.5f);
    return h;
}

}
