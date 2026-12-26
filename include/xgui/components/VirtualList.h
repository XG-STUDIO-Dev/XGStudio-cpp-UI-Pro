// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <string>
#include <vector>

namespace xgui {

class VirtualList : public Control {
public:
    VirtualList();

    void SetItemCount(int n);
    int ItemCount() const { return count_; }
    void SetRowHeight(float h);
    float RowHeight() const { return rowH_; }
    float ContentHeight() const { return (float)count_ * rowH_; }

    void SetTitleProvider(std::function<std::wstring(int)> f) { title_ = std::move(f); Invalidate(); }
    void SetSubtitleProvider(std::function<std::wstring(int)> f) { subtitle_ = std::move(f); Invalidate(); }
    void SetNumberProvider(std::function<std::wstring(int)> f) { number_ = std::move(f); Invalidate(); }

    void SetSelected(int i);
    int Selected() const { return selected_; }

    int LiveRows() const { return (int)slots_.size(); }
    int LastFirst() const { return lastFirst_; }
    int LastLast() const { return lastLast_; }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;

    bool Interactive() const override { return true; }
    int CursorKind() const override { return 1; }
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerLeave() override;
    void OnStyleChanged() override;

private:
    struct Slot {
        int index = -1;
        uint32_t title = 0;
        uint32_t sub = 0;
        uint32_t num = 0;
    };

    Slot& SlotFor(int index, Renderer& r, const TextSpec& ts, const TextSpec& ss, const TextSpec& ns);
    Rect Viewport() const;  // 内容坐标系里可见的那一段
    int IndexAt(const Point& p) const;
    void EnsureSlots(int need);

    int count_ = 0;
    float rowH_ = 56.f;
    int selected_ = -1;
    int hover_ = -1;
    int lastFirst_ = 0;
    int lastLast_ = 0;
    uint32_t textEpoch_ = 0;

    std::function<std::wstring(int)> title_;
    std::function<std::wstring(int)> subtitle_;
    std::function<std::wstring(int)> number_;

    std::vector<Slot> slots_;

    Color rowHover_;
    Color rowSelected_;
    Color accent_;
    Color textColor_;
    Color subColor_;
    Color numColor_;
};

}
