// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Popup.h"
#include "xgui/Renderer.h"

#include <memory>

namespace xgui {

class Popover : public Popup {
public:
    Popover();

    Control* SetContent(std::unique_ptr<Control> content);
    Control* Content() const { return content_.get(); }

    void SetPadding(float p) { pad_ = p; }
    void SetCardWidth(float w) { fixedW_ = w; }  // 0 表示跟内容走
    void SetRadius(float r) { radiusOverride_ = r; }

    Size MeasurePopup(Renderer* r, const Rect& client) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;

private:
    std::unique_ptr<Control> content_;
    float pad_ = 16.f;
    float fixedW_ = 0.f;
    float radiusOverride_ = 0.f;
    Color cardBg_, cardStroke_;
    float radius_ = 8.f;
};

}
