// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Panel.h"
#include "xgui/Renderer.h"

#include <string>

namespace xgui {

class Expander : public Panel {
public:
    Expander();

    void SetHeader(const std::wstring& t);
    const std::wstring& Header() const { return header_; }

    // 拥有内容。再设一次会把旧的删掉。
    void SetContent(Control* c);
    Control* Content() const { return content_; }

    void SetIsExpanded(bool on);
    bool IsExpanded() const { return expanded_; }
    void Toggle() { SetIsExpanded(!expanded_); }

    void SetHeaderHeight(float h) {
        headerH_ = h;
        Invalidate();
    }

    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    bool Tick(float dt) override;
    // 命中只在 header 那一行：内容区各自管自己，折叠时整块不吃点击
    Rect HitBounds() const override { return headerRect_; }
    bool Interactive() const override { return true; }
    int CursorKind() const override { return Disabled() ? 0 : 1; }

    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;
    void OnStyleChanged() override;

private:
    void RequestParentLayout();

    std::wstring header_ = L"Expander";
    Control* content_ = nullptr;
    bool expanded_ = false;
    float progress_ = 0.f;  // 0 = 全折，1 = 全开；动画期间在两者之间
    float headerH_ = 44.f;
    float contentH_ = 0.f;
    Rect headerRect_;

    TextSpec titleSpec_;
    Color cardColor_;
    Color strokeColor_;
    Color hoverColor_;
    Color textColor_;
    Color chevronColor_;
    Color disabledColor_;
    Color focusRing_;
    float radius_ = 6.f;
    bool hovered_ = false;
    bool pressed_ = false;
    bool ticked_ = false;  // 跑过一帧没有：首帧之前改展开态直接跳到位，不播动画
};

}
