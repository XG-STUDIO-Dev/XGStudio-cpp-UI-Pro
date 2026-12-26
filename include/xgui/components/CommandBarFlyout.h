// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Panel.h"
#include "xgui/Renderer.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace xgui {

class Menu;

class CommandBarFlyout : public Panel {
public:
    CommandBarFlyout();
    ~CommandBarFlyout() override;

    int AddCommand(std::wstring label, uint32_t glyph, std::function<void()> cb);
    void ClearCommands();

    int CommandCount() const { return (int)cmds_.size(); }
    // 放不下时是否收进 "…"（默认收）
    void SetOverflow(bool on) { overflow_ = on; Invalidate(); }
    int HiddenCount() const { return hidden_; }
    void Invoke(int i);

    Size Measure(const Size& available, Renderer* renderer) override;
    void OnStyleChanged() override;

    void OnPointerDown(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;
    void PaintCore(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;

private:
    struct Cmd {
        std::wstring label;
        uint32_t glyph = 0;
        std::function<void()> cb;
    };

    void OpenOverflow();

    std::vector<Cmd> cmds_;
    std::vector<Control*> buttons_;
    std::unique_ptr<Menu> menu_;

    Rect overflowRect_;
    bool overflowHot_ = false;
    bool overflowPressed_ = false;
    int hidden_ = 0;
    bool overflow_ = true;

    float btn_ = 40.f;
    float gap_ = 2.f;
    float overW_ = 32.f;

    Color overHover_, overPress_, overFg_;
};

}
