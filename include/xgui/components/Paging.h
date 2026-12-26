// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class PagerControl : public Control {
public:
    PagerControl();

    void SetPageCount(int n);
    int PageCount() const { return count_; }
    void SetPage(int i);
    int Page() const { return page_; }
    void SetOnPage(std::function<void(int)> cb) { onPage_ = std::move(cb); }
    // 按钮边长（32 是 Fluent 的触摸下限）
    void SetButtonSize(float s) {
        btn_ = (std::max)(24.f, s);
        Invalidate();
    }

    int SlotCount() const { return (int)slots_.size(); }
    const std::wstring& SlotText(int i) const;

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

    bool Interactive() const override { return !Disabled(); }
    int CursorKind() const override { return Disabled() ? 0 : 1; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;

private:
    struct Slot {
        bool prev = false;  // "<"
        bool next = false;  // ">"
        bool ellipsis = false;
        int page = -1;
        Rect r;
        std::wstring text;
    };

    void BuildSlots();
    // 数据槽重建了就得立刻按当前 rect_ 重排，否则槽上的矩形全是空的、
    // 点一下就整排画不出来，要等下一次 Arrange（比如滚动）才恢复。
    void LayoutSlots();
    int SlotAt(const Point& p) const;
    void Go(int page);

    int count_ = 0;
    int page_ = 0;
    float btn_ = 32.f;
    float gap_ = 4.f;
    int hot_ = -1;
    int pressed_ = -1;
    std::vector<Slot> slots_;
    std::function<void(int)> onPage_;

    TextSpec spec_;
    Color fg_, fgCurrent_, bgCurrent_, hoverBg_, pressBg_, ellipsisFg_, disabledFg_;
    float radius_ = 4.f;
};

class PipsPager : public Control {
public:
    PipsPager();

    void SetPageCount(int n);
    int PageCount() const { return count_; }
    void SetPage(int i);
    int Page() const { return page_; }
    void SetOnPage(std::function<void(int)> cb) { onPage_ = std::move(cb); }
    // 左右箭头（默认显示）。点箭头翻一页，点到头就停在头。
    void SetArrowButtons(bool on) {
        arrows_ = on;
        Invalidate();
    }
    void SetMaxVisible(int n) {
        maxVisible_ = (std::max)(3, n);
        Invalidate();
    }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

    bool Interactive() const override { return !Disabled(); }
    int CursorKind() const override { return Disabled() ? 0 : 1; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;

private:
    struct Hit {
        enum class Kind { Dot, Prev, Next } kind = Kind::Dot;
        int page = -1;
        Rect r;
    };

    void BuildHits();
    int HitAt(const Point& p) const;
    void Go(int page, int hitIndex);
    int WindowStart() const;

    int count_ = 0;
    int page_ = 0;
    bool arrows_ = true;
    int maxVisible_ = 7;
    float dot_ = 8.f;
    float gap_ = 8.f;
    float arrowW_ = 24.f;
    int hot_ = -1;
    int pressed_ = -1;
    std::vector<Hit> hits_;
    std::function<void(int)> onPage_;

    Color dotRest_, dotActive_, dotHot_, arrowFg_, disabledFg_;
    float radiusHot_ = 4.f;
};

}
