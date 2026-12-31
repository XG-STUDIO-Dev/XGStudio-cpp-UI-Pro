// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"

#include <functional>

namespace xgui {

enum class ScrollAxis { Y, X, Both };

class ScrollView : public Control {
public:
    ScrollView();
    ~ScrollView() override;

    void SetContent(Control* c);
    Control* Content() const { return content_; }

    void SetFixedHeight(float h) { fixedH_ = h; }
    void SetFixedWidth(float w) { fixedW_ = w; }
    // 可滚的轴。默认只滚纵向：内容宽度 = 视口宽度。
    void SetAxis(ScrollAxis a) { axis_ = a; Invalidate(); }
    ScrollAxis Axis() const { return axis_; }
    bool CanScrollX() const { return (axis_ == ScrollAxis::X || axis_ == ScrollAxis::Both); }
    bool CanScrollY() const { return (axis_ == ScrollAxis::Y || axis_ == ScrollAxis::Both); }
    // 卡片底：ListView 这类需要一个可见边界；整页滚动容器不要开
    void SetCard(bool on) { card_ = on; }

    float Offset() const { return offsetY_; }
    float OffsetX() const { return offsetX_; }
    // 祖先链上的浮层摆位靠它把内容坐标折成屏幕坐标
    float ScrollOffset() const override { return offsetY_; }
    float ScrollOffsetX() const override { return offsetX_; }
    float MaxOffset() const;
    float MaxOffsetX() const;
    float ViewportHeight() const { return rect_.h; }
    float ViewportWidth() const { return rect_.w; }
    Rect ViewportInContent() const;

    void ScrollTo(float y);  // 立即
    void ScrollToSmooth(float y);  // 走到 target_，由 Tick 追
    void ScrollBy(float dy);
    void ScrollToX(float x);
    void ScrollToXSmooth(float x);
    void ScrollByX(float dx);
    void ScrollIntoView(const Control* c);
    // 内容自己算出了新高度（虚拟列表按实测行高回填时）：立刻同步滚动条与可滚范围。
    // 不走 Measure 是为了避免在绘制途中重新量整棵树。
    void SetContentHeight(float h);
    void SetContentWidth(float w);

    // 偏移真的变了才回调一次。宿主的浮层是按屏幕坐标摆的，滚起来就错位，
    // 接在这里统一收起（Fluent 的浮层也是滚一下就收）。
    void SetOnScroll(std::function<void()> f) { onScroll_ = std::move(f); }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    bool Tick(float dt) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;

    Rect DamageBounds(const Renderer& renderer) const override;
    bool Interactive() const override { return true; }
    int CursorKind() const override { return scrollbarHot_ || dragging_ ? 1 : 0; }
    bool OnWheel(const Point& p, float delta) override;
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerLeave() override;
    void OnStyleChanged() override;

private:
    void Recompute(float contentW, float contentH);
    Rect ThumbRectV() const;
    Rect TrackRectV() const;
    Rect ThumbRectH() const;
    Rect TrackRectH() const;
    Point ToContent(const Point& p) const;
    float ThumbThickness(float fade) const { return barWidth_ + (barWidthHot_ - barWidth_) * fade; }
    float TrackThickness(float fade) const { return barWidth_ + (trackWidth_ - barWidth_) * fade; }

    Control* content_ = nullptr;
    ScrollAxis axis_ = ScrollAxis::Y;
    float fixedH_ = 0.f;
    float fixedW_ = 0.f;
    float contentH_ = 0.f;
    float contentW_ = 0.f;
    float offsetY_ = 0.f;  // 纵向已滚
    float targetY_ = 0.f;
    float offsetX_ = 0.f;  // 横向已滚
    float targetX_ = 0.f;

    bool scrollbarHot_ = false;  // 竖条悬停
    bool scrollbarHotX_ = false;  // 横条悬停
    bool dragging_ = false;  // 竖条拖动
    bool draggingX_ = false;  // 横条拖动
    // 最后一次指针位置（屏幕坐标）。滚动时用它给内容重发一次 move，
    // 否则鼠标不动、内容滚动后，行 hover 会留在旧的那一行上。
    Point lastPt_{};
    bool hasPt_ = false;
    float grab_ = 0.f;
    float grabX_ = 0.f;
    float fade_ = 0.f;  // 滚动条显隐（0 收起 / 1 悬停或拖动）
    float fadeX_ = 0.f;

    Color thumbColor_;
    Color thumbHotColor_;
    Color cardColor_;
    Color strokeColor_;
    bool card_ = false;
    std::function<void()> onScroll_;
    float barWidth_ = 2.f;
    float barWidthHot_ = 6.f;
    float trackWidth_ = 12.f;
};

}
