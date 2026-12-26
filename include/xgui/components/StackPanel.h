// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Panel.h"

#include <unordered_map>
#include <unordered_set>

namespace xgui {

class StackPanel : public Panel {
public:
    enum class Orientation { Vertical, Horizontal };

    StackPanel();

    void SetOrientation(Orientation o) {
        orient_ = o;
        Invalidate();
    }
    Orientation GetOrientation() const { return orient_; }
    void SetGap(float g) {
        gap_ = g;
        Invalidate();
    }
    float Gap() const { return gap_; }
    void SetCard(bool on, float radius = 8.f) {
        card_ = on;
        radius_ = radius;
        Invalidate();
    }
    // 钉死某个子控件的**主轴**尺寸（水平时是宽，垂直时是高）。
    // 图标按钮那种"内容宽不等于它该占的宽"的格子靠这个。
    void SetChildFixedMain(Control* c, float v) {
        if (c) fixedMain_[c] = v;
        Invalidate();
    }
    // 交叉轴上居中（水平排列时的分隔线、图标按钮）。默认贴顶。
    void SetChildCrossCenter(Control* c) {
        if (c) crossCenter_.insert(c);
        Invalidate();
    }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;
    void PaintCore(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;

private:
    Size ChildMeasureAxis(Control* c, const Size& inner, Renderer* renderer);

    Orientation orient_ = Orientation::Vertical;
    float gap_ = 8.f;
    bool card_ = false;
    float radius_ = 8.f;
    Color cardColor_;
    Color strokeColor_;
    std::unordered_map<Control*, float> fixedMain_;
    std::unordered_set<Control*> crossCenter_;
};

}
