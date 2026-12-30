// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>

namespace xgui {

class Input : public Control {
public:
    explicit Input(const char* name = "input");

    void SetText(const std::wstring& t);  // 外部赋值，光标落到末尾
    const std::wstring& Text() const { return text_; }
    void SetPlaceholder(const std::wstring& p) { placeholder_ = p; }
    void SetMaxLength(int n) { maxLen_ = n; }
    void SetPassword(bool on) { password_ = on; }
    bool Password() const { return password_; }

    void SetOnChange(std::function<void(const std::wstring&)> cb) { onChange_ = std::move(cb); }
    void SetOnSubmit(std::function<void(const std::wstring&)> cb) { onSubmit_ = std::move(cb); }
    void SetOnCommit(std::function<void(const std::wstring&)> cb) { onCommit_ = std::move(cb); }

    bool HasSelection() const { return anchor_ != caret_; }
    int SelStart() const { return (std::min)(anchor_, caret_); }
    int SelEnd() const { return (std::max)(anchor_, caret_); }
    int Caret() const { return caret_; }
    void SelectAll();
    void SetCaret(int index, bool extend = false);
    Rect CaretRect() const { return caretRect_; }

    void SetComposition(const std::wstring& s);
    bool Composing() const { return !composition_.empty(); }
    void CommitText(const std::wstring& s);

    bool Interactive() const override { return !HasState(ControlState::Disabled); }
    int CursorKind() const override { return 2; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnKeyDown(int vk) override;
    void OnChar(wchar_t ch) override;
    void OnActivate() override { SetStateBit(ControlState::Focused, true); }
    bool Tick(float dt) override;

    Size Measure(const Size& available, Renderer* renderer) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    Rect DamageBounds(const Renderer& renderer) const override;
    void OnStyleChanged() override;

protected:
    virtual float LeadingPad() const { return 0.f; }
    virtual float TrailingPad() const { return 0.f; }

    void InsertText(const std::wstring& s);
    bool DeleteSelection();
    void DeleteBackward(bool byWord);
    void DeleteForward(bool byWord);
    void MoveCaretBy(int delta, bool extend, bool byWord);
    void CopyToClipboard(bool cut);
    void PasteFromClipboard();

    uint32_t EnsureLayout(Renderer& renderer);
    float CaretLocalX(Renderer& renderer) const;  // 相对文本起点
    Rect TextArea() const { return textArea_; }
    void UpdateTextArea();
    void ScrollToCaret(Renderer& renderer);
    void NotifyChange();
    std::wstring DisplayText() const;

    std::wstring text_;
    std::wstring placeholder_;
    std::wstring composition_;
    Motion focusM_;
    int anchor_ = 0;
    int caret_ = 0;
    int maxLen_ = 0;
    bool password_ = false;

    float blinkT_ = 0.f;
    bool blinkOn_ = true;
    float scrollX_ = 0.f;

    uint64_t lastClickMs_ = 0;
    Point lastClickPos_;
    int clickCount_ = 0;
    bool dragging_ = false;
    // 拖选阈值：按下后手抖 2px 不算拖选，否则每次点击都糊出一块选区
    Point dragStartPos_;
    int dragStartIdx_ = 0;
    bool dragArmed_ = false;

    Rect textArea_;
    Rect caretRect_;
    uint32_t handle_ = 0xFFFFFFFFu;
    uint32_t handleEpoch_ = 0;
    std::wstring handleText_;
    float handleWidth_ = 0.f;
    Renderer* renderer_ = nullptr;

    std::function<void(const std::wstring&)> onChange_;
    std::function<void(const std::wstring&)> onSubmit_;
    std::function<void(const std::wstring&)> onCommit_;

    Color bg_, bgHover_, bgFocus_, bgDisabled_;
    Color stroke_, strokeHover_, strokeFocus_, strokeDisabled_;
    Color fg_, fgPlaceholder_, fgDisabled_;
    Color accent_, selColor_, caretColor_;
    float padX_ = 10.f, padY_ = 0.f, radius_ = 4.f, lineH_ = 20.f, fontSize_ = 14.f;
    float underlineW_ = 2.f;
    std::wstring family_;
};

}
