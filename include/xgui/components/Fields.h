// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/components/Input.h"

#include <functional>
#include <vector>

namespace xgui {

class PasswordBox : public Input {
public:
    PasswordBox();
    void SetRevealed(bool on);
    bool Revealed() const { return revealed_; }
    void SetEyeGlyphs(uint32_t on, uint32_t off) { eyeOn_ = on; eyeOff_ = off; }
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

protected:
    float TrailingPad() const override { return 28.f; }

private:
    bool revealed_ = false;
    bool hovEye_ = false;
    uint32_t eyeOn_ = 0, eyeOff_ = 0;
    Rect revealRect_;
};

class NumberBox : public Input {
public:
    NumberBox();
    void SetValue(double v);
    double Value() const { return value_; }
    void SetRange(double lo, double hi) { lo_ = lo; hi_ = hi; }
    void SetStep(double s) { step_ = s > 0.0 ? s : 1.0; }
    void SetOnValueChange(std::function<void(double)> cb) { onValue_ = std::move(cb); }
    void Step(double dir);

    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnKeyDown(int vk) override;
    void OnChar(wchar_t ch) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

protected:
    float TrailingPad() const override { return 28.f; }

private:
    void Commit(double v, bool notify);
    Rect UpRect() const;
    Rect DownRect() const;

    double value_ = 0.0, lo_ = -1e9, hi_ = 1e9, step_ = 1.0;
    float btnW_ = 28.f, arrowSize_ = 12.f;
    bool hovUp_ = false, hovDown_ = false;
    Color arrowColor_, arrowHover_;
    std::function<void(double)> onValue_;
};

class AutoSuggestBox : public Input {
public:
    AutoSuggestBox();
    void SetSuggestions(std::vector<std::wstring> items) { items_ = std::move(items); }
    void SetOnQuery(std::function<void(const std::wstring&)> cb) { onQuery_ = std::move(cb); }
    void SetOnSubmitItem(std::function<void(const std::wstring&)> cb) { onItem_ = std::move(cb); }
    bool DropOpen() const { return open_; }
    void SetOpen(bool on) {
        open_ = on && !items_.empty();
        hot_ = -1;
        Invalidate();
    }
    bool WantsOverlay() const override { return open_ && !items_.empty(); }

    void OnChar(wchar_t ch) override;
    void OnKeyDown(int vk) override;
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    bool Tick(float dt) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;
    Rect HitBounds() const override;
    Rect DamageBounds(const Renderer& renderer) const override;

private:
    int ItemAt(const Point& p) const;
    void CommitItem(int idx);

    std::vector<std::wstring> items_;
    int hot_ = -1;
    bool open_ = false;
    float itemH_ = 32.f, panelPad_ = 4.f, gapY_ = 4.f, itemPadX_ = 8.f;
    float panelRadius_ = 8.f;
    Color panelBg_, panelStroke_, itemBg_, itemText_;
    uint32_t shadow_ = 0xFFFFFFFFu;  // 懒建的浮层投影句柄
    uint32_t searchGlyph_ = 0;
    float iconSize_ = 16.f;
    Color iconColor_;
    std::function<void(const std::wstring&)> onQuery_, onItem_;

protected:
    float LeadingPad() const override { return searchGlyph_ ? 26.f : 0.f; }
};

}
