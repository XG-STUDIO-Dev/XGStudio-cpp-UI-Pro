// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/components/Checkbox.h"

#include "xgui/Shapes.h"

namespace xgui {

Checkbox::Checkbox() : Control("checkbox") {
    SetElevationMotion(90.f);
}

void Checkbox::SetChecked(bool on) {
    SetStateBit(ControlState::Checked, on);
    if (on) indeterminate_ = false;
    checkM_.Set(on ? 1.f : 0.f, 0.16f, curves::decelerateMin);
    Invalidate();
}

bool Checkbox::Tick(float dt) { return checkM_.Tick(dt); }

void Checkbox::Toggle() {
    if (indeterminate_) {
        indeterminate_ = false;
        SetStateBit(ControlState::Checked, true);
        checkM_.Set(1.f, 0.16f, curves::decelerateMin);
    } else {
        const bool next = !HasState(ControlState::Checked);
        SetStateBit(ControlState::Checked, next);
        checkM_.Set(next ? 1.f : 0.f, 0.16f, curves::decelerateMin);
    }
    if (onChange_) onChange_(Checked());
}

void Checkbox::OnActivate() {
    if (HasState(ControlState::Disabled)) return;
    Toggle();
}

void Checkbox::OnStyleChanged() {
    const StyleSnapshot& s = Style();
    boxBg_ = s.ColorOf("checkbox.bg", Color::Hex(0xFFFFFFFF));
    boxBgHover_ = s.ColorOf("checkbox.bg.hover", Color::Hex(0xFFF5F5F5));
    boxBgPressed_ = s.ColorOf("checkbox.bg.pressed", Color::Hex(0xFFEBEBEB));
    boxBgChecked_ = s.ColorOf("checkbox.bg.checked", Color::Hex(0xFF0F6CBD));
    boxBgDisabled_ = s.ColorOf("checkbox.bg.disabled", Color::Hex(0xFFF0F0F0));
    boxBorder_ = s.ColorOf("checkbox.border", Color::Hex(0xFF868686));
    boxBorderHover_ = s.ColorOf("checkbox.border.hover", Color::Hex(0xFF5C5C5C));
    boxBorderDisabled_ = s.ColorOf("checkbox.border.disabled", Color::Hex(0xFFD6D6D6));
    checkColor_ = s.ColorOf("checkbox.check.color", Color::Hex(0xFFFFFFFF));
    labelColor_ = s.ColorOf("checkbox.fg", Color::Hex(0xFF1B1B1B));
    labelDisabled_ = s.ColorOf("checkbox.fg.disabled", Color::Hex(0xFFBDBDBD));
    focusRing_ = s.ColorOf("checkbox.focusRing", Color::Hex(0xFF1B1B1B));
    boxSize_ = s.Number("checkbox.box.size", boxSize_);
    gap_ = s.Number("checkbox.gap", gap_);
    radius_ = s.Number("checkbox.radius", radius_);
    spec_.family = s.TextOf("font.family", spec_.family.c_str());
    spec_.size = s.Number("checkbox.font.size", 14.0);
    spec_.lineHeight = s.Number("checkbox.font.line", 20.0);
}

Size Checkbox::Measure(const Size& available, Renderer* renderer) {
    float h = boxSize_;
    float w = boxSize_;
    if (!label_.empty()) {
        w += gap_;
        if (renderer) {
            Rect b = renderer->TextBounds(renderer->AddText(label_, spec_, 1e6f));
            w += b.w;
            h = (std::max)(h, b.h);
        } else {
            w += spec_.size * 3.f;
        }
    }
    return Size{ (std::min)(w, available.w), h };
}

void Checkbox::Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) {
    PaintBox(renderer, dl, style, checkM_.Value(), indeterminate_);
}

void Checkbox::PaintProgress(Renderer& renderer, DrawList& dl, const StyleSnapshot& style, float progress) {
    PaintBox(renderer, dl, style, Clampf(progress, 0.f, 1.f), false);
}

void Checkbox::PaintBox(Renderer& renderer, DrawList& dl, const StyleSnapshot& style, float progress, bool indeterminate) {
    (void)style;
    if (rect_.Empty()) return;

    bool dis = HasState(ControlState::Disabled);
    float ckT = Clampf(progress, 0.f, 1.f);

    Rect box(rect_.x, rect_.y + (rect_.h - boxSize_) * 0.5f, boxSize_, boxSize_);
    float r = EffectiveRadius(radius_, box.w, box.h);

    float hovT = dis ? 0.f : HoverT();
    float prsT = dis ? 0.f : PressT();
    Color bg = dis ? boxBgDisabled_ : Blend(boxBg_, boxBgHover_, boxBgPressed_, hovT, prsT);
    Color bd = dis ? boxBorderDisabled_ : Blend(boxBorder_, boxBorderHover_, boxBorderHover_, hovT, prsT);
    if (!dis && ckT > 0.f) bd = bd.Mix(boxBgChecked_, Clampf(ckT / 0.45f, 0.f, 1.f));

    if (bg.a > 0.f) dl.FillRound(box, r, bg);
    if (!dis && !indeterminate && ckT > 0.001f) {
        float grow = Clampf(ckT / 0.55f, 0.f, 1.f);
        grow = 1.f - (1.f - grow) * (1.f - grow);
        float inset = box.w * 0.30f * (1.f - grow);
        Rect fill(box.x + inset, box.y + inset, box.w - inset * 2.f, box.h - inset * 2.f);
        float fr = EffectiveRadius(radius_ + inset * 0.35f, fill.w, fill.h);
        dl.FillRound(fill, fr, boxBgChecked_);
    }
    dl.StrokeRound(box, r, 1.f, bd);

    const Color mark = checkColor_.WithAlpha(checkColor_.a * (dis ? 0.45f : 1.f));
    if (indeterminate) {
        if (ckT > 0.001f) {
            float cy = box.y + box.h * 0.5f;
            float hw = box.w * 0.24f * ckT;
            dl.Line(Point(box.x + box.w * 0.5f - hw, cy), Point(box.x + box.w * 0.5f + hw, cy), 2.f, mark);
        }
    } else if (ckT > 0.15f) {
        const float x1 = box.x + box.w * 0.24f, y1 = box.y + box.h * 0.52f;
        const float x2 = box.x + box.w * 0.44f, y2 = box.y + box.h * 0.72f;
        const float x3 = box.x + box.w * 0.78f, y3 = box.y + box.h * 0.30f;
        const float len1 = std::hypot(x2 - x1, y2 - y1);
        const float len2 = std::hypot(x3 - x2, y3 - y2);
        const float strokeT = Clampf((ckT - 0.15f) / 0.85f, 0.f, 1.f);
        const float lead = strokeT * (len1 + len2);
        const float sw = 1.8f;
        if (lead > 0.f) {
            if (lead <= len1) {
                const float t = lead / len1;
                dl.Line(Point(x1, y1), Point(x1 + (x2 - x1) * t, y1 + (y2 - y1) * t), sw, mark);
            } else {
                dl.Line(Point(x1, y1), Point(x2, y2), sw, mark);
                const float t = Clampf((lead - len1) / len2, 0.f, 1.f);
                dl.Line(Point(x2, y2), Point(x2 + (x3 - x2) * t, y2 + (y3 - y2) * t), sw, mark);
            }
        }
    }

    if (!label_.empty()) {
        uint32_t h = renderer.AddText(label_, spec_, rect_.w);
        Rect b = renderer.TextBounds(h);
        float x = box.R() + gap_;
        dl.Text(h, Rect(x, rect_.y + (rect_.h - b.h) * 0.5f, b.w + 1.f, b.h),
                dis ? labelDisabled_ : labelColor_);
    }

    if (HasState(ControlState::Focused) && FocusVisible()) {
        dl.StrokeRound(Rect(box.x - 2.f, box.y - 2.f, box.w + 4.f, box.h + 4.f), r + 2.f, 2.f,
                       focusRing_);
    }
}

}
