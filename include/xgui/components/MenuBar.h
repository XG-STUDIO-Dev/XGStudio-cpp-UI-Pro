// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace xgui {

class Menu;

class MenuBar : public Control {
public:
    MenuBar();
    ~MenuBar() override;

    void AddItem(std::wstring text, std::function<void(Menu&)> fill);
    void ClearItems();

    int ItemCount() const { return (int)items_.size(); }
    Rect ItemRect(int i) const;
    int OpenIndex() const { return open_; }

    void OpenItem(int i);
    void CloseMenu();

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;
    Rect DamageBounds(const Renderer& renderer) const override;

    bool Interactive() const override { return !Disabled(); }
    int CursorKind() const override { return Disabled() ? 0 : 2; }
    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;
    void OnActivate() override;

private:
    struct Item {
        std::wstring text;
        std::function<void(Menu&)> fill;
        Rect r;
        float textW = 0.f;
    };

    void LayoutItems();
    int IndexAt(const Point& p) const;

    std::vector<Item> items_;
    std::unique_ptr<Menu> menu_;
    int open_ = -1;
    int hot_ = -1;
    int pressed_ = -1;

    TextSpec spec_;
    Color fg_, fgOpen_, hoverBg_, pressBg_, openBg_;
    float padX_ = 12.f;
    float gap_ = 2.f;
    float h_ = 32.f;
};

}
