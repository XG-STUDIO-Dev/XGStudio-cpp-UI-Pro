// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Panel.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class TabView : public Panel {
public:
    TabView();
    ~TabView() override;

    int AddTab(std::wstring header, uint32_t glyph = 0);
    void RemoveTab(int i);
    void ClearTabs();

    int TabCount() const { return (int)tabs_.size(); }
    const std::wstring& Header(int i) const;
    void SetHeader(int i, std::wstring h);
    void SetTabIcon(int i, uint32_t glyph);
    void SetTabClosable(int i, bool on);
    bool TabClosable(int i) const;

    Control* Content(int i) const;
    void SetContent(int i, Control* c);

    int SelectedIndex() const { return selected_; }
    void SetSelectedIndex(int i);
    void SetOnSelectionChanged(std::function<void(int)> cb) { onSelect_ = std::move(cb); }
    void SetOnTabCloseRequested(std::function<void(int)> cb) { onClose_ = std::move(cb); }

    void SetAllowAddTab(bool on);
    void SetOnAddTabRequested(std::function<void()> cb) { onAdd_ = std::move(cb); }

    Rect TabRect(int i) const;
    float TabScrollOffset() const { return xOffset_; }

    Size Measure(const Size& available, Renderer* renderer) override;
    void OnStyleChanged() override;

    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerLeave() override;
    bool OnWheel(const Point& p, float delta) override;

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;
    void PaintCore(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;

private:
    struct Tab {
        std::wstring header;
        uint32_t glyph = 0;
        Control* content = nullptr;
        bool closable = true;
        float w = 0.f;
        float x = 0.f;  // 相对标签栏原点的位置（不含滚动偏移）
    };

    void LayoutTabs(float availW);
    void MeasureTabs(Renderer* renderer);
    int TabAt(const Point& p) const;  // 点在哪个标签上（含关闭键）
    int CloseAt(const Point& p) const;  // 点在哪个关闭键上
    bool AddRectAt(const Point& p) const;
    void MoveTab(int from, int to);
    void EnsureVisible(int i);
    void RefreshContents();
    void DropContent(Control* c);

    std::vector<Tab> tabs_;
    int selected_ = -1;
    int hot_ = -1;
    int hotClose_ = -1;
    int pressed_ = -1;
    bool pressedClose_ = false;

    float dragStartX_ = 0.f;
    int dragFrom_ = -1;
    int dragTo_ = -1;
    bool dragging_ = false;

    float xOffset_ = 0.f;
    float contentW_ = 0.f;

    bool allowAdd_ = true;
    Rect tabsRect_;
    Rect addRect_;

    TextSpec spec_;
    Color fg_, fgSel_, hoverBg_, pressBg_, selBg_, headerBg_, stroke_, sep_, closeFg_, closeHoverBg_, addFg_;
    float tabH_ = 32.f;
    float headerPad_ = 8.f;
    float tabPadL_ = 8.f;
    float tabPadR_ = 4.f;
    float closeW_ = 32.f;
    float closeIcon_ = 16.f;
    float iconSize_ = 16.f;
    float addW_ = 32.f;
    float addH_ = 24.f;
    float radius_ = 8.f;

    std::function<void(int)> onSelect_;
    std::function<void(int)> onClose_;
    std::function<void()> onAdd_;
};

}
