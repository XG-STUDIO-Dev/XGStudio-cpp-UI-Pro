// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class TitleBar : public Control {
public:
    enum class Button { None, Back, Minimize, Maximize, Close };

    TitleBar();

    void SetTitle(std::wstring t) {
        title_ = std::move(t);
        Invalidate();
    }
    const std::wstring& Title() const { return title_; }

    void SetSubtitle(std::wstring t) {
        subtitle_ = std::move(t);
        Invalidate();
    }

    // 左侧图标（图标字体码位）。0 表示不画。
    void SetIcon(uint32_t glyph) {
        icon_ = glyph;
        Invalidate();
    }
    // 返回键（导航场景）。默认不显示。
    void SetShowBack(bool on) {
        showBack_ = on;
        Invalidate();
    }
    void SetMaximized(bool on) {
        if (maximized_ == on) return;
        maximized_ = on;
        Invalidate();
    }
    bool Maximized() const { return maximized_; }

    void SetOnButton(std::function<void(Button)> cb) { onButton_ = std::move(cb); }
    void SetOnBack(std::function<void()> cb) { onBack_ = std::move(cb); }

    Rect ButtonRect(Button b) const;
    bool IsDragArea(const Point& p) const;
    Button HotButton() const { return hot_; }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;
    Rect DamageBounds(const Renderer& renderer) const override;

    bool Interactive() const override { return true; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;
    void OnActivate() override;

private:
    struct Slot {
        Button b = Button::None;
        Rect r;
    };
    void LayoutButtons();
    Button ButtonAt(const Point& p) const;
    void DrawGlyph(DrawList& dl, Button b, const Rect& box, const Color& c) const;

    std::wstring title_ = L"未命名窗口";
    std::wstring subtitle_;
    uint32_t icon_ = 0;
    bool showBack_ = false;
    bool maximized_ = false;

    Button hot_ = Button::None;
    Button pressed_ = Button::None;
    std::vector<Slot> slots_;

    std::function<void(Button)> onButton_;
    std::function<void()> onBack_;

    TextSpec spec_, subSpec_;
    Color fg_, subFg_, hoverBg_, pressBg_, closeHover_, closePress_, closeFg_;
    float h_ = 32.f;
    float btnW_ = 46.f;
    float iconSize_ = 16.f;
    float backW_ = 32.f;
    float glyphSize_ = 10.f;
    float padL_ = 8.f;
    std::wstring iconFile_;
};

class AppWindowTitleBar {
public:
    static bool ExtendIntoTitleBar(void* hwnd);
    static bool HandleNcCalcSize(void* hwnd, int wParam, void* lParam, bool customFrame);
};

}
