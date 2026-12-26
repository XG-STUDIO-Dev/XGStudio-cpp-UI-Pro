// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Easing.h"
#include "xgui/Types.h"

#include <cmath>

namespace xgui {

namespace motion {

constexpr float ultraFast = 50.f;
constexpr float faster = 100.f;
constexpr float fast = 150.f;
constexpr float normal = 200.f;
constexpr float slow = 300.f;
constexpr float slower = 400.f;

}

struct Motion {
    float from = 0.f;
    float to = 0.f;
    float value = 0.f;
    float elapsed = 0.f;
    float dur = 0.f;  // 秒
    CubicBezier ease = curves::decelerateMid;
    bool running = false;

    bool Settled() const { return !running; }
    float Target() const { return to; }
    float Value() const { return value; }

    void Jump(float v) {
        from = to = value = v;
        elapsed = 0.f;
        running = false;
    }

    // 目标未变就不重启动画，避免每帧 Set 把 elapsed 清零导致永远走不到头
    void Set(float target, float seconds, const CubicBezier& c = curves::decelerateMid) {
        if (target == to) return;
        to = target;
        dur = seconds;
        ease = c;
        from = value;
        elapsed = 0.f;
        if (dur <= 0.f || from == to) {
            value = to;
            running = false;
        } else {
            running = true;
        }
    }

    bool Tick(float dt) {
        if (!running) return false;
        elapsed += dt;
        float t = dur > 0.f ? elapsed / dur : 1.f;
        if (t >= 1.f) {
            value = to;
            running = false;
        } else {
            value = Lerp(from, to, ease.Eval(t));
        }
        return true;
    }
};

inline Color Blend(Color rest, Color hover, Color press, float hoverT, float pressT) {
    Color c = rest.Mix(hover, Clampf(hoverT, 0.f, 1.f));
    return c.Mix(press, Clampf(pressT, 0.f, 1.f));
}

// 弹簧。跟 Motion 的区别：目标变了不会重头计时，而是带着当前速度继续追，
// 中途改向也不会顿一下，还能过冲。滑块、拖拽这类"跟手"的东西用它。
struct Spring {
    float value = 0.f;
    float target = 0.f;
    float velocity = 0.f;
    float stiffness = 220.f;  // 越大越快
    float damping = 24.f;

    void Jump(float v) {
        value = target = v;
        velocity = 0.f;
    }
    float Value() const { return value; }
    void SetTarget(float t) { target = t; }

    bool Tick(float dt) {
        if (dt <= 0.f) return false;
        const float eps = 0.0004f;
        if (std::fabs(value - target) < eps && std::fabs(velocity) < eps) {
            const bool snap = (value != target);
            value = target;
            velocity = 0.f;
            return snap;
        }
        int steps = (int)std::ceil(dt / 0.004f);
        if (steps < 1) steps = 1;
        if (steps > 16) steps = 16;
        const float h = dt / (float)steps;
        for (int i = 0; i < steps; ++i) {
            const float a = -stiffness * (value - target) - damping * velocity;
            velocity += a * h;
            value += velocity * h;
        }
        return true;
    }
};

}
