// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"

#include <unordered_map>

namespace xgui {

class Panel : public Control {
public:
    explicit Panel(const char* name);
    ~Panel() override;

    // 加进来就归本容器所有（析构时 delete）。没挂主题的自动继承本容器的。
    // 注意：这和 Control::AddChild 是两套语义 —— 基类那条只登记父子关系，
    // 不管生死；Panel 这条是"收养"。
    void AddChild(Control* c);
    void Add(Control* c) { AddChild(c); }
    void DetachChild(Control* c);
    void RemoveAndDelete(Control* c);
    void ClearChildren();

    void AttachTheme(Theme* theme);
    void OnStyleChanged() override;

    void SetPadding(const Insets& in) { pad_ = in; }
    const Insets& Padding() const { return pad_; }
    Rect InnerRect() const;

    // 卡片底：圆角 + 1px 描边，画在子控件之前。
    // 用 surface.overlay 而不是 surface.card —— card 在演示主题里被钉成白色，
    // 深色模式下会变一块白板。
    void SetCard(bool on, float radius = 8.f) {
        card_ = on;
        cardR_ = radius;
        Invalidate();
    }
    bool Card() const { return card_; }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    Rect DamageBounds(const Renderer& renderer) const override;
    bool Tick(float dt) override;

    bool Interactive() const override { return true; }
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerLeave() override;
    bool OnWheel(const Point& p, float delta) override;

    Control* HitChild(const Point& p) const;
    void InvalidateChildLayout(Control* c);
    Control* HoverChild() const { return hoverChild_; }
    Control* PressedChild() const { return pressedChild_; }

protected:
    virtual Size MeasureCore(const Size& available, Renderer* renderer) = 0;
    virtual void ArrangeCore(const Rect& inner) = 0;
    // 背景（卡片底、网格线之类）。默认什么都不画，子控件由基类统一画。
    virtual void PaintCore(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) {
        (void)renderer;
        (void)dl;
        (void)style;
    }

    // 量一个子控件并把结果记进缓存。renderer 为空时（Arrange 阶段）直接用缓存，
    // 否则会把文字重量一遍，宽度还可能因为可用宽不同而变，摆出来的位置跟着抖。
    Size ChildMeasure(Control* c, const Size& available, Renderer* renderer);
    Size DesiredOf(Control* c) const;
    void SetDesired(Control* c, const Size& s) { desired_[c] = s; }
    void ForgetDesired() { desired_.clear(); }

private:
    void AttachDeep(Control* c);

    Insets pad_{};
    bool card_ = false;
    float cardR_ = 8.f;
    std::unordered_map<Control*, Size> desired_;
    Control* hoverChild_ = nullptr;
    Control* pressedChild_ = nullptr;
};

}
