// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/components/GridView.h"

#include "xgui/Renderer.h"
#include "xgui/components/ScrollView.h"

#include <algorithm>
#include <cmath>

namespace xgui {

namespace {

void AttachDeep(Control* c, Theme* theme) {
    if (!c) return;
    c->AttachTheme(theme);
    for (Control* child : c->Children()) AttachDeep(child, theme);
}

}  // namespace

GridView::GridView() : Control("gridview") {
    A11y().role = "grid";
}

void GridView::SetItemCount(int n) {
    count_ = (std::max)(0, n);
    for (auto it = selectedItems_.begin(); it != selectedItems_.end();) {
        if (*it >= count_) it = selectedItems_.erase(it);
        else ++it;
    }
    if (selected_ >= count_) selected_ = selectedItems_.empty() ? -1 : *selectedItems_.rbegin();
    if (selectionAnchor_ >= count_) selectionAnchor_ = selected_;
    for (size_t i = 0; i < instances_.size(); ++i) ReturnToPool(i);
    live_.clear();
    pool_.clear();
    for (size_t i = 0; i < instances_.size(); ++i) pool_.push_back(i);
    RebuildLayout(lastW_);
    Invalidate();
}

void GridView::SetCellSize(float w, float h) {
    cellW_ = (std::max)(1.f, w);
    cellH_ = (std::max)(1.f, h);
    RebuildLayout(lastW_);
    Invalidate();
}

void GridView::SetGap(float x, float y) {
    gapX_ = (std::max)(0.f, x);
    gapY_ = (std::max)(0.f, y);
    RebuildLayout(lastW_);
    Invalidate();
}

void GridView::SetPadding(const Insets& in) {
    pad_ = in;
    RebuildLayout(lastW_);
    Invalidate();
}

void GridView::NotifyScrollView() {
    for (Control* p = Parent(); p; p = p->Parent()) {
        if (auto* sv = dynamic_cast<ScrollView*>(p)) {
            sv->SetContentHeight(contentH_);
            break;
        }
    }
}

void GridView::RebuildLayout(float width) {
    if (width <= 0.f) return;
    lastW_ = width;
    const float usable = (std::max)(0.f, width - pad_.H());
    const float stride = cellW_ + gapX_;
    const int possible = stride > 0.f
                             ? (std::max)(1, (int)std::floor((usable + gapX_) / stride))
                             : 1;
    columns_ = count_ > 0 ? (std::min)(possible, count_) : 1;
    rows_ = count_ > 0 ? (count_ + columns_ - 1) / columns_ : 0;
    contentH_ = rows_ > 0
                    ? pad_.t + rows_ * cellH_ + (rows_ - 1) * gapY_ + pad_.b
                    : pad_.V();
    NotifyScrollView();
}

Rect GridView::Viewport() const {
    Rect visible = rect_;
    for (const Control* p = Parent(); p; p = p->Parent()) {
        const auto* sv = dynamic_cast<const ScrollView*>(p);
        if (!sv) continue;
        const Rect inContent = sv->ViewportInContent();
        const float top = (std::max)(rect_.y, inContent.y);
        const float bottom = (std::min)(rect_.B(), inContent.B());
        visible = Rect(rect_.x, top, rect_.w, (std::max)(0.f, bottom - top));
        break;
    }
    return visible;
}

Size GridView::Measure(const Size& available, Renderer*) {
    const float width = available.w > 0.f && available.w < 1e5f
                            ? available.w
                            : (lastW_ > 0.f ? lastW_ : 400.f);
    RebuildLayout(width);
    return Size{ available.w > 0.f ? available.w : width, contentH_ };
}

void GridView::Arrange(const Rect& r) {
    rect_ = r;
    RebuildLayout(r.w);
    LayoutWindow(nullptr);
}

Control* GridView::TakeFromPool(int kind) {
    for (size_t i = 0; i < pool_.size(); ++i) {
        const size_t slot = pool_[i];
        if (instances_[slot].kind != kind) continue;
        pool_.erase(pool_.begin() + (long)i);
        return instances_[slot].c;
    }
    return nullptr;
}

void GridView::ReturnToPool(size_t slot) {
    Instance& instance = instances_[slot];
    if (!instance.c || instance.index < 0) return;
    if (releaser_) releaser_(instance.index, instance.c);
    if (instance.c->Parent() == this) RemoveChild(instance.c);
    instance.c->SetStateBit(ControlState::Hovered, false);
    instance.c->SetStateBit(ControlState::Pressed, false);
    instance.c->SetStateBit(ControlState::Selected, false);
    if (hoverChild_ == instance.c) hoverChild_ = nullptr;
    if (pressedChild_ == instance.c) pressedChild_ = nullptr;
    instance.index = -1;
    pool_.push_back(slot);
}

Control* GridView::EnsureItem(int index, Renderer*) {
    auto it = live_.find(index);
    if (it != live_.end()) return instances_[it->second].c;

    const int kind = kindOf_ ? kindOf_(index) : 0;
    Control* item = TakeFromPool(kind);
    size_t slot = 0;
    if (item) {
        for (size_t i = 0; i < instances_.size(); ++i) {
            if (instances_[i].c == item) {
                slot = i;
                break;
            }
        }
        instances_[slot].index = index;
    } else {
        item = creator_ ? creator_(index) : nullptr;
        if (!item) return nullptr;
        owned_.emplace_back(item);
        instances_.push_back(Instance{ item, kind, index });
        slot = instances_.size() - 1;
    }

    if (binder_) binder_(index, item);
    if (!item->GetTheme()) AttachDeep(item, GetTheme());
    if (item->Parent() != this) AddChild(item);
    item->SetStateBit(ControlState::Selected, IsSelected(index));
    live_[index] = slot;
    return item;
}

void GridView::LayoutWindow(Renderer* renderer) {
    if (count_ <= 0 || rect_.Empty() || columns_ <= 0) return;
    const Rect visible = Viewport();
    if (visible.Empty()) return;

    const float strideY = cellH_ + gapY_;
    const float top = visible.y - rect_.y - pad_.t;
    const float bottom = visible.B() - rect_.y - pad_.t;
    int first = top > 0.f ? (int)std::floor(top / strideY) : 0;
    int last = bottom > 0.f ? (int)std::ceil(bottom / strideY) : 1;
    first = (std::max)(0, (std::min)(first, rows_ - 1));
    last = (std::max)(first + 1, (std::min)(last, rows_));
    firstRow_ = first;
    lastRow_ = last;

    const int firstIndex = first * columns_;
    const int lastIndex = (std::min)(count_, last * columns_);
    for (auto it = live_.begin(); it != live_.end();) {
        if (it->first < firstIndex || it->first >= lastIndex) {
            ReturnToPool(it->second);
            it = live_.erase(it);
        } else {
            ++it;
        }
    }

    for (int index = firstIndex; index < lastIndex; ++index) {
        Control* item = EnsureItem(index, renderer);
        if (!item) continue;
        const int row = index / columns_;
        const int col = index % columns_;
        const float x = rect_.x + pad_.l + col * (cellW_ + gapX_);
        const float y = rect_.y + pad_.t + row * strideY;
        item->Arrange(Rect(x, y, cellW_, cellH_));
    }
}

void GridView::Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot&) {
    if (rect_.Empty() || count_ <= 0) return;
    LayoutWindow(&renderer);
    for (const auto& pair : live_) {
        Control* item = instances_[pair.second].c;
        if (item && !item->Bounds().Empty()) item->Paint(renderer, dl, item->Style());
    }
}

Rect GridView::DamageBounds(const Renderer& renderer) const {
    Rect damage = rect_;
    for (const auto& pair : live_) {
        Control* item = instances_[pair.second].c;
        if (item) damage = damage.Union(item->DamageBounds(renderer));
    }
    return damage;
}

int GridView::IndexAt(const Point& p) const {
    if (count_ <= 0 || rect_.Empty()) return -1;
    const float x = p.x - rect_.x - pad_.l;
    const float y = p.y - rect_.y - pad_.t;
    if (x < 0.f || y < 0.f) return -1;
    const float strideX = cellW_ + gapX_;
    const float strideY = cellH_ + gapY_;
    const int col = strideX > 0.f ? (int)std::floor(x / strideX) : 0;
    const int row = strideY > 0.f ? (int)std::floor(y / strideY) : 0;
    if (col < 0 || col >= columns_ || row < 0 || row >= rows_) return -1;
    if (x - col * strideX >= cellW_ || y - row * strideY >= cellH_) return -1;
    const int index = row * columns_ + col;
    return index < count_ ? index : -1;
}

Control* GridView::HitChild(const Point& p) const {
    const int index = IndexAt(p);
    auto it = live_.find(index);
    if (it == live_.end()) return nullptr;
    Control* item = instances_[it->second].c;
    return item && item->HitBounds().Contains(p) ? item : nullptr;
}

void GridView::SyncSelectionState() {
    for (const auto& pair : live_) {
        Control* item = instances_[pair.second].c;
        if (item) item->SetStateBit(ControlState::Selected, IsSelected(pair.first));
    }
}

void GridView::NotifySelectionChanged(const std::set<int>& before, int beforePrimary) {
    if (before == selectedItems_ && beforePrimary == selected_) return;
    if (onSelectionChanged_) onSelectionChanged_(selected_);
}

std::vector<int> GridView::SelectedItems() const {
    return std::vector<int>(selectedItems_.begin(), selectedItems_.end());
}

void GridView::SetMultiSelect(bool on) {
    if (multiSelect_ == on) return;
    const std::set<int> before = selectedItems_;
    const int beforePrimary = selected_;
    multiSelect_ = on;
    if (!multiSelect_) {
        selectedItems_.clear();
        if (selected_ >= 0) selectedItems_.insert(selected_);
    }
    SyncSelectionState();
    NotifySelectionChanged(before, beforePrimary);
    Invalidate();
}

void GridView::SetSelected(int index) {
    SetSelection(index, false, false);
}

void GridView::SetSelection(int index, bool toggle, bool range) {
    if (index < 0 || index >= count_) index = -1;
    const std::set<int> before = selectedItems_;
    const int beforePrimary = selected_;

    if (!multiSelect_ || (!toggle && !range)) {
        selectedItems_.clear();
        if (index >= 0) selectedItems_.insert(index);
        selected_ = index;
        selectionAnchor_ = index;
    } else if (toggle) {
        if (index >= 0 && selectedItems_.find(index) != selectedItems_.end())
            selectedItems_.erase(index);
        else if (index >= 0)
            selectedItems_.insert(index);
        selected_ = index;
        selectionAnchor_ = index;
        if (selected_ < 0 && !selectedItems_.empty()) selected_ = *selectedItems_.rbegin();
    } else if (range) {
        const int anchor = selectionAnchor_ >= 0 ? selectionAnchor_ : index;
        selectedItems_.clear();
        if (index >= 0) {
            const int lo = (std::min)(anchor, index);
            const int hi = (std::max)(anchor, index);
            for (int i = lo; i <= hi; ++i) selectedItems_.insert(i);
        }
        selected_ = index;
    }

    SyncSelectionState();
    NotifySelectionChanged(before, beforePrimary);
    Invalidate();
}

void GridView::OnPointerDown(const Point& p) {
    const int index = IndexAt(p);
    if (index >= 0) {
        const bool toggle = multiSelect_ && (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool range = multiSelect_ && (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        SetSelection(index, toggle, range);
    }
    if (Control* item = HitChild(p)) {
        pressedChild_ = item;
        item->SetStateBit(ControlState::Pressed, true);
        item->OnPointerDown(p);
    }
}

void GridView::OnPointerMove(const Point& p) {
    Control* item = HitChild(p);
    if (item != hoverChild_) {
        if (hoverChild_) {
            hoverChild_->SetStateBit(ControlState::Hovered, false);
            hoverChild_->OnPointerLeave();
        }
        hoverChild_ = item;
        if (item) item->SetStateBit(ControlState::Hovered, true);
    }
    if (item) item->OnPointerMove(p);
}

void GridView::OnPointerUp(const Point& p) {
    Control* item = pressedChild_;
    pressedChild_ = nullptr;
    if (!item) return;
    item->SetStateBit(ControlState::Pressed, false);
    item->OnPointerUp(p);
    if (HitChild(p) == item) item->OnActivate();
}

void GridView::OnPointerLeave() {
    if (hoverChild_) {
        hoverChild_->SetStateBit(ControlState::Hovered, false);
        hoverChild_->OnPointerLeave();
        hoverChild_ = nullptr;
    }
    if (pressedChild_) {
        pressedChild_->SetStateBit(ControlState::Pressed, false);
        pressedChild_ = nullptr;
    }
    for (const auto& pair : live_) {
        Control* item = instances_[pair.second].c;
        if (item) item->OnPointerLeave();
    }
}

bool GridView::Tick(float dt) {
    bool moved = false;
    for (const auto& pair : live_) {
        Control* item = instances_[pair.second].c;
        if (!item) continue;
        if (item->TickAnimation(dt)) moved = true;
        if (item->Tick(dt)) moved = true;
    }
    return moved;
}

bool GridView::OnWheel(const Point& p, float delta) {
    if (Control* item = HitChild(p)) return item->OnWheel(p, delta);
    return false;
}

void GridView::OnKeyDown(int vk) {
    if (count_ <= 0 || Disabled()) return;
    int next = selected_ < 0 ? 0 : selected_;
    const int page = (std::max)(1, lastRow_ - firstRow_) * columns_;
    switch (vk) {
    case VK_LEFT:  --next; break;
    case VK_RIGHT: ++next; break;
    case VK_UP:    next -= columns_; break;
    case VK_DOWN:  next += columns_; break;
    case VK_HOME:  next = 0; break;
    case VK_END:   next = count_ - 1; break;
    case VK_PRIOR: next -= page; break;
    case VK_NEXT:  next += page; break;
    default: return;
    }
    next = (std::max)(0, (std::min)(next, count_ - 1));
    const bool range = multiSelect_ && (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    SetSelection(next, false, range);
    ScrollToIndex(next);
}

void GridView::OnActivate() {
    auto it = live_.find(selected_);
    if (it == live_.end()) return;
    if (Control* item = instances_[it->second].c) item->OnActivate();
}

void GridView::ScrollToIndex(int index) {
    if (count_ <= 0) return;
    index = (std::max)(0, (std::min)(index, count_ - 1));
    const float y = rect_.y + pad_.t + (index / columns_) * (cellH_ + gapY_) - 8.f;
    for (Control* p = Parent(); p; p = p->Parent()) {
        if (auto* sv = dynamic_cast<ScrollView*>(p)) {
            sv->ScrollToSmooth(y - sv->Bounds().y);
            return;
        }
    }
}

}  // namespace xgui
