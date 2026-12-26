// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Popup.h"
#include "xgui/Renderer.h"

#include <string>
#include <vector>

namespace xgui {

class Renderer;

class Menu : public Popup {
public:
    Menu();

    size_t AddItem(std::wstring text, uint32_t glyph = 0);
    size_t AddItem(std::wstring text, std::wstring shortcut, uint32_t glyph = 0);
    size_t AddToggle(std::wstring text, bool checked, uint32_t glyph = 0);
    void AddSeparator();

    void SetChecked(size_t i, bool on);
    bool Checked(size_t i) const;
    void SetEnabledItem(size_t i, bool on);
    void SetText(size_t i, std::wstring text);
    void SetDanger(size_t i, bool on);
    size_t Count() const { return items_.size(); }

    // 点了某项：回调里参数是下标（分隔线不会触发）
    void SetOnPick(std::function<void(size_t)> cb) { onPick_ = std::move(cb); }
    void SetMinWidth(float w) { minW_ = w; }
    // 打开时默认高亮哪一项（-1 无）
    void SetActiveItem(int i) { active_ = i; }
    void SetCheckGlyph(uint32_t cp) { checkGlyph_ = cp; }
    void SetListboxMode();
    void PrepareOpen();

    Size Measure(const Size& available, Renderer* renderer) override {
        (void)available; (void)renderer;
        return Size{ rect_.w, rect_.h };  // 尺寸由 MeasurePopup 定，这里只满足接口
    }
    Size MeasurePopup(Renderer* r, const Rect& client) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    bool OnWheel(const Point& p, float delta) override;
    bool PopupKey(int vk) override;

private:
    struct Item {
        std::wstring text;
        std::wstring shortcut;
        uint32_t glyph = 0;
        bool separator = false;
        bool danger = false;
        bool checked = false;
        bool enabled = true;
    };

    int IndexAt(const Point& p) const;
    bool HasIconColumn() const;
    float GapAfter(size_t i) const;
    float ContentTop(size_t i) const;
    float RowTop(size_t i) const;
    void EnsureActiveVisible();
    void Activate(int idx);

    std::vector<Item> items_;
    int hot_ = -1;
    int pressed_ = -1;
    int active_ = -1;
    bool listboxMode_ = false;
    bool keyNav_ = false;
    float minW_ = 0.f;
    uint32_t checkGlyph_ = 0;
    float scrollY_ = 0.f;
    float contentH_ = 0.f;

    Color cardBg_, cardStroke_, itemFg_, itemFgDisabled_, itemHover_, itemPressed_, focusStroke_,
        accent_, dangerFg_, sepColor_;
    float radius_ = 8.f, padV_ = 4.f, padH_ = 4.f, rowH_ = 32.f, rowPadX_ = 12.f;
    float rowGap_ = 0.f, iconSize_ = 16.f, gap_ = 10.f, shortcutGap_ = 24.f, sepH_ = 9.f;
    TextSpec spec_, shortcutSpec_;

    std::function<void(size_t)> onPick_;
};

}
