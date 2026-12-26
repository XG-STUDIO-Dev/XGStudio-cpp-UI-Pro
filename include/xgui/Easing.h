// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

namespace xgui {

struct CubicBezier {
    float x1 = 0.f;
    float y1 = 0.f;
    float x2 = 0.f;
    float y2 = 1.f;

    float Eval(float x) const;

    bool IsLinear() const { return x1 == y1 && x2 == y2; }
};

namespace curves {

constexpr CubicBezier linear{ 0.f, 0.f, 1.f, 1.f };

constexpr CubicBezier easyEase{ 0.33f, 0.f, 0.67f, 1.f };  // 慢-快-慢
constexpr CubicBezier easyEaseMax{ 0.60f, 0.f, 0.20f, 1.f };  // 两端更慢

constexpr CubicBezier decelerateMin{ 0.20f, 0.f, 0.40f, 1.f };
constexpr CubicBezier decelerateMid{ 0.f, 0.f, 0.f, 1.f };
constexpr CubicBezier decelerateMax{ 0.10f, 0.90f, 0.20f, 1.f };

constexpr CubicBezier accelerateMin{ 0.30f, 0.f, 0.80f, 0.15f };
constexpr CubicBezier accelerateMid{ 0.50f, 0.f, 1.f, 1.f };
constexpr CubicBezier accelerateMax{ 0.90f, 0.10f, 1.f, 0.20f };

}
}
