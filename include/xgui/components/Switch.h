// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>

namespace xgui {

class Switch : public Control {
public:
    Switch();

    void SetOn(bool on);
    bool On() const { return HasState(ControlState::Checked); }
    void SetOnChange(std::function<void(bool)> cb) { onChange_ = std::move(cb); }

    bool Interactive() const override { return !HasState(ControlState::Disabled); }
    int CursorKind() const override { return 1; }
    void OnActivate() override;

    Size Measure(const Size& available, Renderer* renderer) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;
    bool Tick(float dt) override;

private:
    void Retarget();

    Color trackOff_, trackOffHover_, trackOffPressed_;
    Color trackOn_, trackOnHover_, trackOnPressed_;
    Color trackDisabled_;
    Color thumbOff_, thumbOn_, thumbDisabled_;
    Color borderOff_, borderOn_;
    float trackW_ = 40.f;
    float trackH_ = 20.f;
    float thumbR_ = 7.f;
    float motion_ = 150.f;

    float pos_ = 0.f;  // 0 关 / 1 开
    float posFrom_ = 0.f;
    float posElapsed_ = 0.f;
    bool moving_ = false;
    std::function<void(bool)> onChange_;
};

}
