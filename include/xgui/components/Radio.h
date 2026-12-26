// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>

namespace xgui {

class Radio : public Control {
public:
    Radio();

    void SetLabel(std::wstring t) { label_ = std::move(t); }
    void SetChecked(bool on) { SetStateBit(ControlState::Checked, on); }
    bool Checked() const { return HasState(ControlState::Checked); }
    void SetOnSelect(std::function<void()> cb) { onSelect_ = std::move(cb); }

    bool Interactive() const override { return !HasState(ControlState::Disabled); }
    int CursorKind() const override { return 1; }
    void OnActivate() override;

    Size Measure(const Size& available, Renderer* renderer) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;
    bool Tick(float dt) override;

private:
    std::wstring label_;
    TextSpec spec_;
    // 内点生长进度 0..1。放在 Tick 里跟状态对齐，这样组内互斥把
    // 别的 Radio 取消时也能走收缩动画，而不是"啪"地消失。
    Motion dotM_;
    std::function<void()> onSelect_;

    Color bg_, bgHover_, bgPressed_, bgDisabled_;
    Color border_, borderHover_, borderDisabled_;
    Color dot_, labelColor_, labelDisabled_;
    Color focusRing_;
    float size_ = 20.f;
    float dotRatio_ = 0.42f;
    float gap_ = 8.f;
};

}
