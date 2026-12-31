// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/components/ScrollView.h"

#include "xgui/Renderer.h"

#include <algorithm>
#include <cmath>

namespace xgui {

namespace {
constexpr float kWheelStep = 72.f;  // 一格滚轮的位移，和画廊一致
constexpr float kSmoothTau = 0.055f;  // 平滑滚动的指数时间常数（秒）
constexpr float kFadeSpeed = 0.09f;  // 滚动条淡入淡出的时间常数
constexpr float kInfinite = 1e6f;
constexpr float kThumbMin = 32.f;
constexpr float kBarInset = 2.f;
constexpr float kBarPad = 4.f;
constexpr float kBarHit = 16.f;
constexpr float kArrowZone = 14.f;
}

ScrollView::ScrollView() : Control("scrollview") {
    A11y().role = "pane";
}

ScrollView::~ScrollView() {
    // SetContent 之后所有权归我：contents 可能是 VirtualList / VirtualStack，
    // 而它们又持有自己的内容，链式析构才不会漏。
    if (content_ && content_->Parent() == this) {
        RemoveChild(content_);
        delete content_;
    }
    content_ = nullptr;
}

void ScrollView::SetContent(Control* c) {
    if (content_ == c) return;
    if (content_ && content_->Parent() == this) RemoveChild(content_);
    content_ = c;
    if (content_) {
        AddChild(content_);
        content_->AttachTheme(GetTheme());
    }
    Invalidate();
}

void ScrollView::OnStyleChanged() {
    const StyleSnapshot& s = Style();
    thumbColor_ = s.ColorOf("scrollbar.thumb", Color::Hex(0x66000000));
    thumbHotColor_ = s.ColorOf("scrollbar.thumb.hover", Color::Hex(0x80000000));
    barWidth_ = s.Number("bar.width", 2.f);
    barWidthHot_ = s.Number("bar.width.hover", 6.f);
    trackWidth_ = s.Number("bar.track.width", 12.f);
    cardColor_ = s.ColorOf("surface.card", Color::Hex(0xFFFFFFFF));
    strokeColor_ = s.ColorOf("stroke.subtle", Color::Hex(0xFFE0E0E0));
}

Size ScrollView::Measure(const Size& available, Renderer* r) {
    contentH_ = 0.f;
    contentW_ = 0.f;
    // 能滚的轴给无限，让内容自己决定有多长；不能滚的轴给死视口尺寸。
    Size avail = available;
    if (CanScrollX()) avail.w = kInfinite;
    if (CanScrollY()) avail.h = kInfinite;
    if (content_) {
        const Size want = content_->Measure(avail, r);
        contentW_ = want.w;
        contentH_ = want.h;
    }
    const bool boundedW = available.w > 0.f && available.w < 1e5f;
    const bool boundedH = available.h > 0.f && available.h < 1e5f;
    const float w = fixedW_ > 0.f ? fixedW_ : (boundedW ? available.w : contentW_);
    const float h = fixedH_ > 0.f ? fixedH_ : (boundedH ? available.h : contentH_);
    return Size{ w, h };
}

void ScrollView::Arrange(const Rect& r) {
    rect_ = r;
    if (content_) {
        // 能滚的轴：内容至少铺满视口（否则滚动范围里会出现"内容比视口短"的怪态）
        const float cw = CanScrollX() ? (std::max)(contentW_, r.w) : r.w;
        const float ch = CanScrollY() ? (std::max)(contentH_, r.h) : r.h;
        content_->Arrange(Rect(r.x, r.y, cw, ch));
    }
    Recompute(contentW_, contentH_);
}

void ScrollView::Recompute(float contentW, float contentH) {
    contentW_ = contentW;
    contentH_ = contentH;
    const float maxY = (std::max)(0.f, contentH_ - rect_.h);
    const float maxX = (std::max)(0.f, contentW_ - rect_.w);
    offsetY_ = Clampf(offsetY_, 0.f, maxY);
    targetY_ = Clampf(targetY_, 0.f, maxY);
    offsetX_ = Clampf(offsetX_, 0.f, maxX);
    targetX_ = Clampf(targetX_, 0.f, maxX);
}

void ScrollView::SetContentHeight(float h) {
    if (std::fabs(h - contentH_) < 0.5f) return;
    Recompute(contentW_, h);
    Invalidate();
}

void ScrollView::SetContentWidth(float w) {
    if (std::fabs(w - contentW_) < 0.5f) return;
    Recompute(w, contentH_);
    Invalidate();
}

float ScrollView::MaxOffset() const {
    return (std::max)(0.f, contentH_ - rect_.h);
}

float ScrollView::MaxOffsetX() const {
    return (std::max)(0.f, contentW_ - rect_.w);
}

Rect ScrollView::ViewportInContent() const {
    return Rect(rect_.x, rect_.y + offsetY_, rect_.w, rect_.h);
}

Rect ScrollView::TrackRectV() const {
    const float t = TrackThickness(Clampf(fade_, 0.f, 1.f));
    const float bottomPad = MaxOffsetX() > 0.f ? t + kBarPad : kBarInset;
    return Rect(rect_.R() - kBarInset - t, rect_.y + kBarPad, t,
                (std::max)(0.f, rect_.h - kBarPad - bottomPad));
}

Rect ScrollView::TrackRectH() const {
    const float t = TrackThickness(Clampf(fadeX_, 0.f, 1.f));
    const float rightPad = MaxOffset() > 0.f ? t + kBarPad : kBarInset;
    return Rect(rect_.x + kBarPad, rect_.B() - kBarInset - t,
                (std::max)(0.f, rect_.w - kBarPad - rightPad), t);
}

Rect ScrollView::ThumbRectV() const {
    const Rect track = TrackRectV();
    const float maxOff = MaxOffset();
    if (maxOff <= 0.f || track.h < 24.f) return Rect();
    const float zone = track.h >= 64.f ? kArrowZone * Clampf(fade_, 0.f, 1.f) : 0.f;
    const float areaY = track.y + zone;
    const float areaH = (std::max)(1.f, track.h - zone * 2.f);
    const float ratio = Clampf(rect_.h / (std::max)(1.f, contentH_), 0.f, 1.f);
    const float thumbH = (std::min)((std::max)(kThumbMin, areaH * ratio), areaH);
    const float thumbW = (std::min)(ThumbThickness(Clampf(fade_, 0.f, 1.f)), track.w);
    const float k = offsetY_ / maxOff;
    return Rect(track.x + (track.w - thumbW) * 0.5f, areaY + (areaH - thumbH) * k, thumbW, thumbH);
}

Rect ScrollView::ThumbRectH() const {
    const Rect track = TrackRectH();
    const float maxOff = MaxOffsetX();
    if (maxOff <= 0.f || track.w < 24.f) return Rect();
    const float ratio = Clampf(rect_.w / (std::max)(1.f, contentW_), 0.f, 1.f);
    const float thumbW = (std::min)((std::max)(kThumbMin, track.w * ratio), track.w);
    const float thumbH = (std::min)(ThumbThickness(Clampf(fadeX_, 0.f, 1.f)), track.h);
    const float k = offsetX_ / maxOff;
    return Rect(track.x + (track.w - thumbW) * k, track.y + (track.h - thumbH) * 0.5f, thumbW, thumbH);
}

Point ScrollView::ToContent(const Point& p) const {
    return Point(p.x + offsetX_, p.y + offsetY_);
}

void ScrollView::ScrollTo(float y) {
    const float maxOff = MaxOffset();
    const float next = Clampf(y, 0.f, maxOff);
    const bool moved = std::fabs(next - offsetY_) > 0.01f;
    offsetY_ = next;
    targetY_ = next;
    if (moved && onScroll_) onScroll_();
    Invalidate();
}

void ScrollView::ScrollToSmooth(float y) {
    targetY_ = Clampf(y, 0.f, MaxOffset());
    Invalidate();
}

void ScrollView::ScrollBy(float dy) {
    ScrollToSmooth(targetY_ + dy);
}

void ScrollView::ScrollToX(float x) {
    const float maxOff = MaxOffsetX();
    const float next = Clampf(x, 0.f, maxOff);
    const bool moved = std::fabs(next - offsetX_) > 0.01f;
    offsetX_ = next;
    targetX_ = next;
    if (moved && onScroll_) onScroll_();
    Invalidate();
}

void ScrollView::ScrollToXSmooth(float x) {
    targetX_ = Clampf(x, 0.f, MaxOffsetX());
    Invalidate();
}

void ScrollView::ScrollByX(float dx) {
    ScrollToXSmooth(targetX_ + dx);
}

void ScrollView::ScrollIntoView(const Control* c) {
    if (!c) return;
    const Rect b = c->Bounds();
    const float top = b.y - rect_.y;
    const float bottom = top + b.h;
    if (top < offsetY_) ScrollToSmooth(top - 8.f);
    else if (bottom > offsetY_ + rect_.h) ScrollToSmooth(bottom - rect_.h + 8.f);

    if (CanScrollX()) {
        const float left = b.x - rect_.x;
        const float right = left + b.w;
        if (left < offsetX_) ScrollToXSmooth(left - 8.f);
        else if (right > offsetX_ + rect_.w) ScrollToXSmooth(right - rect_.w + 8.f);
    }
}

bool ScrollView::Tick(float dt) {
    bool moved = false;
    // 内容里的动画也要推：复选框打勾、嵌套列表追平滑位置都靠这里，
    // 否则深层控件永远不会动（它们不在宿主的遍历表里）。
    if (content_) {
        if (content_->TickAnimation(dt)) moved = true;
        if (content_->Tick(dt)) moved = true;
    }
    const float k = 1.f - std::exp(-dt / kSmoothTau);
    if (std::fabs(targetY_ - offsetY_) > 0.05f) {
        offsetY_ += (targetY_ - offsetY_) * k;
        if (std::fabs(targetY_ - offsetY_) < 0.4f) offsetY_ = targetY_;
        if (onScroll_) onScroll_();
        moved = true;
    }
    if (std::fabs(targetX_ - offsetX_) > 0.05f) {
        offsetX_ += (targetX_ - offsetX_) * k;
        if (std::fabs(targetX_ - offsetX_) < 0.4f) offsetX_ = targetX_;
        if (onScroll_) onScroll_();
        moved = true;
    }
    // 内容跟着滚了，指针没动但"指针底下是哪个控件"变了：
    // 用最后已知的指针位置再发一次 move，行 hover / 时停提示才会跟到新内容上。
    if (moved && hasPt_ && content_) content_->OnPointerMove(ToContent(lastPt_));
    const float kf = 1.f - std::exp(-dt / kFadeSpeed);
    const float wantV = (dragging_ || scrollbarHot_) ? 1.f : 0.f;
    const float wantH = (draggingX_ || scrollbarHotX_) ? 1.f : 0.f;
    if (std::fabs(fade_ - wantV) > 0.004f) {
        fade_ += (wantV - fade_) * kf;
        moved = true;
    } else if (fade_ != wantV) {
        fade_ = wantV;
        moved = true;
    }
    if (std::fabs(fadeX_ - wantH) > 0.004f) {
        fadeX_ += (wantH - fadeX_) * kf;
        moved = true;
    } else if (fadeX_ != wantH) {
        fadeX_ = wantH;
        moved = true;
    }
    return moved;
}

void ScrollView::Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) {
    if (rect_.Empty()) return;

    if (card_) {
        dl.FillRound(rect_, 8.f, style.ColorOf("surface.overlay", Color::Hex(0xFFFFFFFF)));
        dl.StrokeRound(rect_, 8.f, 1.f, style.ColorOf("stroke.subtle", Color::Hex(0xFFE0E0E0)));
    }

    dl.PushClip(rect_);
    if (content_) {
        dl.PushTranslate(-offsetX_, -offsetY_);
        content_->Paint(renderer, dl, content_->Style());
        dl.PopTransform();
    }
    dl.PopClip();

    // overlay 滚动条：静止是贴近边缘的 2px 细条；悬停或拖动时浮出 12px 淡色胶囊轨道，
    // 滑块长到 6px 并加深颜色。胶囊上下两端各留 14px 放折叠箭头，不加分隔线。
    const Color base = thumbColor_;
    const Color hot = thumbHotColor_;
    if (MaxOffset() > 0.f) {
        const float k = Clampf(fade_, 0.f, 1.f);
        const Rect track = TrackRectV();
        if (k > 0.01f) dl.FillRound(track, track.w * 0.5f, hot.WithAlpha(0.10f * k));
        if (track.h >= 64.f && k > 0.01f) {
            const Color ac = hot.WithAlpha(0.45f * k);
            const float cx = track.CX();
            const float ax = 3.2f;
            const float ay = 2.1f;
            const float topCY = track.y + kArrowZone * 0.5f;
            const float botCY = track.B() - kArrowZone * 0.5f;
            dl.Line(Point(cx - ax, topCY + ay), Point(cx, topCY - ay), 1.3f, ac);
            dl.Line(Point(cx, topCY - ay), Point(cx + ax, topCY + ay), 1.3f, ac);
            dl.Line(Point(cx - ax, botCY - ay), Point(cx, botCY + ay), 1.3f, ac);
            dl.Line(Point(cx, botCY + ay), Point(cx + ax, botCY - ay), 1.3f, ac);
        }
        const Rect thumb = ThumbRectV();
        if (!thumb.Empty()) {
            Color c = base.Mix(hot, k);
            c.a *= 0.6f + 0.4f * k;
            dl.FillRound(thumb, thumb.w * 0.5f, c);
        }
    }
    if (MaxOffsetX() > 0.f) {
        const float k = Clampf(fadeX_, 0.f, 1.f);
        const Rect track = TrackRectH();
        if (k > 0.01f) dl.FillRound(track, track.h * 0.5f, hot.WithAlpha(0.10f * k));
        const Rect thumb = ThumbRectH();
        if (!thumb.Empty()) {
            Color c = base.Mix(hot, k);
            c.a *= 0.6f + 0.4f * k;
            dl.FillRound(thumb, thumb.h * 0.5f, c);
        }
    }
}

Rect ScrollView::DamageBounds(const Renderer&) const {
    return rect_;
}

bool ScrollView::OnWheel(const Point& p, float delta) {
    // 内容优先：里面可能还嵌着一个自己能滚的列表。它不吃了才轮到这一层。
    if (content_ && content_->OnWheel(ToContent(p), delta)) return true;
    if (MaxOffset() > 0.f) {
        ScrollBy(-delta * kWheelStep);
        return true;
    }
    // 纵着没得滚但横着有（比如一排横排卡片）：滚轮直接给横向，
    // 免得用户以为这地方不能滚。
    if (MaxOffsetX() > 0.f) {
        ScrollByX(-delta * kWheelStep);
        return true;
    }
    return false;
}

void ScrollView::OnPointerDown(const Point& p) {
    const bool canY = MaxOffset() > 0.f;
    const bool canX = MaxOffsetX() > 0.f;
    if (!canY && !canX) {
        if (content_) content_->OnPointerDown(ToContent(p));
        return;
    }
    const bool inV = Rect(rect_.R() - kBarHit, rect_.y, kBarHit, rect_.h).Contains(p);
    const bool inH = Rect(rect_.x, rect_.B() - kBarHit, rect_.w, kBarHit).Contains(p);
    if (canY && inV) {
        const Rect track = TrackRectV();
        if (track.h >= 64.f) {
            if (p.y < track.y + kArrowZone) {
                ScrollBy(-64.f);
                return;
            }
            if (p.y >= track.B() - kArrowZone) {
                ScrollBy(64.f);
                return;
            }
        }
        const Rect thumb = ThumbRectV();
        if (!thumb.Empty() && thumb.Inflate(2.f).Contains(p)) {
            dragging_ = true;
            grab_ = p.y - thumb.y;
            SetStateBit(ControlState::Pressed, true);
            Invalidate();
            return;
        }
    }
    if (canX && inH) {
        const Rect thumb = ThumbRectH();
        if (!thumb.Empty() && thumb.Inflate(2.f).Contains(p)) {
            draggingX_ = true;
            grabX_ = p.x - thumb.x;
            SetStateBit(ControlState::Pressed, true);
            Invalidate();
            return;
        }
    }
    if (canY && inV) {
        ScrollToSmooth(targetY_ + (p.y < ThumbRectV().y ? -rect_.h : rect_.h));
        return;
    }
    if (canX && inH) {
        ScrollToXSmooth(targetX_ + (p.x < ThumbRectH().x ? -rect_.w : rect_.w));
        return;
    }
    if (content_) content_->OnPointerDown(ToContent(p));
}

void ScrollView::OnPointerMove(const Point& p) {
    lastPt_ = p;
    hasPt_ = true;
    if (dragging_) {
        const Rect track = TrackRectV();
        const Rect thumb = ThumbRectV();
        const float zone = track.h >= 64.f ? kArrowZone * Clampf(fade_, 0.f, 1.f) : 0.f;
        const float span = track.h - zone * 2.f - thumb.h;
        if (span > 1.f) ScrollTo(Clampf((p.y - grab_ - track.y - zone) / span, 0.f, 1.f) * MaxOffset());
        return;
    }
    if (draggingX_) {
        const Rect track = TrackRectH();
        const Rect thumb = ThumbRectH();
        const float span = track.w - thumb.w;
        if (span > 1.f) ScrollToX(Clampf((p.x - grabX_ - track.x) / span, 0.f, 1.f) * MaxOffsetX());
        return;
    }
    const bool hotY = MaxOffset() > 0.f && Rect(rect_.R() - kBarHit, rect_.y, kBarHit, rect_.h).Contains(p);
    const bool hotX = MaxOffsetX() > 0.f && Rect(rect_.x, rect_.B() - kBarHit, rect_.w, kBarHit).Contains(p);
    if (hotY != scrollbarHot_ || hotX != scrollbarHotX_) {
        scrollbarHot_ = hotY;
        scrollbarHotX_ = hotX;
        Invalidate();
    }
    if (content_) content_->OnPointerMove(ToContent(p));
}

void ScrollView::OnPointerUp(const Point& p) {
    if (dragging_ || draggingX_) {
        dragging_ = false;
        draggingX_ = false;
        SetStateBit(ControlState::Pressed, false);
        Invalidate();
        return;
    }
    if (content_) content_->OnPointerUp(ToContent(p));
}

void ScrollView::OnPointerLeave() {
    hasPt_ = false;
    if (scrollbarHot_ || scrollbarHotX_) {
        scrollbarHot_ = false;
        scrollbarHotX_ = false;
        Invalidate();
    }
    // 内容也要知道指针出去了，否则行的 hover 底色会留在原地
    if (content_) content_->OnPointerLeave();
}

}
