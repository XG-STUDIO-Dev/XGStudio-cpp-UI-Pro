// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Types.h"

namespace xgui {

struct ShadowLayer {
    float sigma = 4.f;  // 高斯标准差（DIP），约等于 blur 半径的一半
    float dx = 0.f;
    float dy = 2.f;
    Color color = Color::Black(0.32f);
};

struct ShadowSpec {
    static const int kMaxLayers = 3;
    ShadowLayer layers[kMaxLayers];
    int count = 1;

    ShadowSpec() = default;
    explicit ShadowSpec(const ShadowLayer& one) : count(1) { layers[0] = one; }
};

}
