// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class SelectorBar : public Control {
public:
    SelectorBar();

    void AddItem(const std::wstring& text);
    void SetItems(std::vector<std::wstring> items);
    int ItemCount() const { return (int)items_.size(); }

    void SetSelected(int i);
    int Selected() const { return selected_; }
    void SetOnSelect(std::function<void(int)> f) { onSelect_ = std::move(f); }

    void SetItemHeight(float h) {
        itemH_ = h;
        Invalidate();
    }
    void SetEqualWidth(bool on) {
        equal_ = on;
        Invalidate();
    }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    bool Tick(float dt) override;
    void OnStyleChanged() override;

    Rect ItemRect(int i) const {
        return (i >= 0 && i < (int)itemRect_.size()) ? itemRect_[(size_t)i] : Rect();
    }
    Rect PillRect() const { return Rect(pillX_, rect_.y + (rect_.h - 28.f) * 0.5f, pillW_, 28.f); }

    bool Interactive() const override { return true; }
    int CursorKind() const override { return (!Disabled() && hover_ >= 0) ? 1 : 0; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;

private:
    void Layout();

    std::vector<std::wstring> items_;
    std::vector<float> itemW_;
    std::vector<Rect> itemRect_;

    int selected_ = 0;
    int hover_ = -1;
    int pressed_ = -1;

    float pillX_ = 0.f;
    float pillW_ = 0.f;
    bool pillInit_ = false;

    float itemH_ = 36.f;
    float padH_ = 12.f;
    float gap_ = 2.f;
    float radius_ = 6.f;

    TextSpec spec_;
    Color textColor_;
    Color textOnColor_;  // 选中项文字（Fluent 用 accent 色）
    Color pillColor_;
    Color hoverColor_;
    Color lineColor_;
    Color disabledColor_;
    Color focusRing_;

    bool equal_ = false;
    std::function<void(int)> onSelect_;
};

}
