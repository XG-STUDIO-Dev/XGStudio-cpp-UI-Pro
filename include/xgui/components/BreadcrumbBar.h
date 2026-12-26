// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class BreadcrumbBar : public Control {
public:
    BreadcrumbBar();

    void SetItems(std::vector<std::wstring> items);
    const std::vector<std::wstring>& Items() const { return items_; }
    void AddItem(const std::wstring& t);
    void Clear();

    void SetOnItemClick(std::function<void(int)> f) { onClick_ = std::move(f); }
    void SetItemHeight(float h) {
        itemH_ = h;
        Invalidate();
    }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

    bool Folded() const { return folded_; }
    size_t VisibleCount() const { return itemRect_.size(); }
    int VisibleIndexAt(size_t k) const { return k < itemIndex_.size() ? itemIndex_[k] : -1; }
    Rect VisibleRectAt(size_t k) const { return k < itemRect_.size() ? itemRect_[k] : Rect(); }
    float TotalWidth() const { return totalW_; }

    bool Interactive() const override { return true; }
    int CursorKind() const override { return (!Disabled() && hover_ >= 0) ? 1 : 0; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;

private:
    void Layout(float x, float availW);

    std::vector<std::wstring> items_;
    std::vector<float> itemW_;  // 每项的实际占位宽（文本 + 左右 padding）
    std::vector<Rect> itemRect_;
    std::vector<int> itemIndex_;  // itemRect_ 对应的原始下标
    Rect dotsRect_;
    float totalW_ = 0.f;
    bool folded_ = false;
    int headCount_ = 0;

    float itemH_ = 32.f;
    float padH_ = 8.f;
    float gap_ = 4.f;
    float dotsW_ = 22.f;

    TextSpec itemSpec_;
    TextSpec lastSpec_;
    TextSpec sepSpec_;

    Color textColor_;
    Color dimColor_;
    Color hoverColor_;
    Color sepColor_;
    Color disabledColor_;
    Color focusRing_;

    int hover_ = -1;
    int pressed_ = -1;
    std::function<void(int)> onClick_;
};

}
