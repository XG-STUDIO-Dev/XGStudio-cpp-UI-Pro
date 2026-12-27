// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/components/TreeView.h"

#include "xgui/Renderer.h"
#include "xgui/components/ScrollView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace xgui {

namespace {

constexpr int kRoot = -1;
constexpr float kRowInset = 4.f;
constexpr float kChevronSize = 16.f;
constexpr float kTextGap = 4.f;

}  // namespace

TreeView::TreeView() : Control("treeview") {
    A11y().role = "tree";
    textSpec_.family = L"Segoe UI";
    textSpec_.size = 14.f;
    textSpec_.weight = 400;
    textSpec_.ellipsis = true;
}

void TreeView::SetNodes(std::vector<Node> nodes) {
    nodes_ = std::move(nodes);
    nodeIndex_.clear();
    for (size_t i = 0; i < nodes_.size(); ++i) {
        if (nodes_[i].id < 0 || nodeIndex_.find(nodes_[i].id) != nodeIndex_.end())
            nodes_[i].id = (NodeId)i;
        nodeIndex_[nodes_[i].id] = i;
    }

    std::set<NodeId> valid;
    for (const Node& node : nodes_) valid.insert(node.id);
    for (Node& node : nodes_) {
        if (node.parent != kRoot && valid.find(node.parent) == valid.end())
            node.parent = kRoot;
    }

    for (auto it = selected_.begin(); it != selected_.end();) {
        if (nodeIndex_.find(*it) == nodeIndex_.end()) it = selected_.erase(it);
        else ++it;
    }
    if (nodeIndex_.find(primarySelected_) == nodeIndex_.end())
        primarySelected_ = selected_.empty() ? -1 : *selected_.rbegin();
    if (nodeIndex_.find(selectionAnchor_) == nodeIndex_.end())
        selectionAnchor_ = primarySelected_;

    RebuildIndex();
    RebuildVisible();
    SyncSelection();
    Invalidate();
}

void TreeView::RebuildIndex() {
    children_.roots.clear();
    children_.byParent.clear();
    for (size_t i = 0; i < nodes_.size(); ++i) {
        const Node& node = nodes_[i];
        if (node.parent == kRoot || nodeIndex_.find(node.parent) == nodeIndex_.end())
            children_.roots.push_back(node.id);
        else
            children_.byParent[node.parent].push_back(node.id);
    }
}

void TreeView::AppendVisible(NodeId parent, int depth, std::set<NodeId>* path) {
    const std::vector<NodeId>* list = nullptr;
    if (parent == kRoot) {
        list = &children_.roots;
    } else {
        auto it = children_.byParent.find(parent);
        if (it != children_.byParent.end()) list = &it->second;
    }
    if (!list) return;

    for (NodeId id : *list) {
        const Node* node = Find(id);
        if (!node) continue;
        visible_.push_back(VisibleNode{ node->id, depth });
        if (!node->expanded) continue;
        if (!path->insert(node->id).second) continue;
        AppendVisible(node->id, depth + 1, path);
        path->erase(node->id);
    }
}

void TreeView::RebuildVisible() {
    visible_.clear();
    std::set<NodeId> path;
    AppendVisible(kRoot, 0, &path);
    RebuildMetrics();
}

void TreeView::RebuildMetrics() {
    contentH_ = pad_.t + pad_.b + rowH_ * (float)visible_.size();
    NotifyScrollView();
}

void TreeView::NotifyScrollView() {
    for (Control* p = Parent(); p; p = p->Parent()) {
        if (auto* scroll = dynamic_cast<ScrollView*>(p)) {
            // TreeView is the scroll content, so its layout rect must grow with
            // expansion before the next clipped paint.
            if (rect_.h < contentH_ || std::fabs(rect_.h - contentH_) > 0.5f)
                rect_.h = contentH_;
            scroll->SetContentHeight(contentH_);
            return;
        }
    }
}

const TreeView::Node* TreeView::Find(NodeId id) const {
    auto it = nodeIndex_.find(id);
    return it == nodeIndex_.end() ? nullptr : &nodes_[it->second];
}

TreeView::Node* TreeView::Find(NodeId id) {
    auto it = nodeIndex_.find(id);
    return it == nodeIndex_.end() ? nullptr : &nodes_[it->second];
}

bool TreeView::HasChildren(NodeId id) const {
    auto it = children_.byParent.find(id);
    return it != children_.byParent.end() && !it->second.empty();
}

bool TreeView::IsNodeDisabled(NodeId id) const {
    const Node* node = Find(id);
    return !node || node->disabled;
}

bool TreeView::SetExpanded(NodeId id, bool expanded) {
    Node* node = Find(id);
    if (!node || !HasChildren(id) || node->expanded == expanded) return false;
    node->expanded = expanded;
    RebuildVisible();
    if (onExpandedChanged_) onExpandedChanged_(id, expanded);
    Invalidate();
    return true;
}

bool TreeView::IsExpanded(NodeId id) const {
    const Node* node = Find(id);
    return node && node->expanded;
}

bool TreeView::ToggleExpanded(NodeId id) {
    return SetExpanded(id, !IsExpanded(id));
}

void TreeView::SetRowHeight(float h) {
    rowH_ = (std::max)(16.f, h);
    RebuildMetrics();
    Invalidate();
}

void TreeView::SetIndent(float px) {
    indent_ = (std::max)(8.f, px);
    Invalidate();
}

void TreeView::SetPadding(const Insets& in) {
    pad_ = in;
    RebuildMetrics();
    Invalidate();
}

void TreeView::SetMultiSelect(bool on) {
    if (multiSelect_ == on) return;
    const std::set<NodeId> before = selected_;
    const NodeId beforePrimary = primarySelected_;
    multiSelect_ = on;
    if (!multiSelect_) {
        selected_.clear();
        if (primarySelected_ >= 0) selected_.insert(primarySelected_);
    }
    SyncSelection();
    NotifySelectionChanged(before, beforePrimary);
    Invalidate();
}

void TreeView::SetDragReorderEnabled(bool on) {
    if (dragReorderEnabled_ == on) return;
    dragReorderEnabled_ = on;
    if (!on) {
        dragCandidate_ = false;
        dragging_ = false;
        dragNode_ = -1;
        dropRow_ = -1;
        SetStateBit(ControlState::Dragging, false);
    }
    Invalidate();
}

std::vector<TreeView::NodeId> TreeView::SelectedNodes() const {
    return std::vector<NodeId>(selected_.begin(), selected_.end());
}

void TreeView::SyncSelection() {
    if (primarySelected_ >= 0) A11y().value = std::to_string(primarySelected_);
}

void TreeView::NotifySelectionChanged(const std::set<NodeId>& before, NodeId beforePrimary) {
    if (before == selected_ && beforePrimary == primarySelected_) return;
    if (onSelectionChanged_) onSelectionChanged_(SelectedNodes());
}

void TreeView::SetSelected(NodeId id) {
    SetSelection(id, false, false);
}

void TreeView::SetSelection(NodeId id, bool toggle, bool range) {
    if (Find(id) == nullptr || IsNodeDisabled(id)) id = -1;
    const std::set<NodeId> before = selected_;
    const NodeId beforePrimary = primarySelected_;

    if (!multiSelect_ || (!toggle && !range)) {
        selected_.clear();
        if (id >= 0) selected_.insert(id);
        primarySelected_ = id;
        selectionAnchor_ = id;
    } else if (toggle) {
        if (id >= 0 && selected_.find(id) != selected_.end())
            selected_.erase(id);
        else if (id >= 0)
            selected_.insert(id);
        primarySelected_ = id;
        selectionAnchor_ = id;
        if (primarySelected_ < 0 && !selected_.empty())
            primarySelected_ = *selected_.rbegin();
    } else if (range) {
        const int anchor = selectionAnchor_;
        const auto findVisible = [&](NodeId value) {
            for (size_t i = 0; i < visible_.size(); ++i)
                if (visible_[i].id == value) return (int)i;
            return -1;
        };
        const int a = findVisible(anchor);
        const int b = findVisible(id);
        selected_.clear();
        if (b >= 0) {
            const int lo = a >= 0 ? (std::min)(a, b) : b;
            const int hi = a >= 0 ? (std::max)(a, b) : b;
            for (int i = lo; i <= hi; ++i) {
                if (!IsNodeDisabled(visible_[(size_t)i].id))
                    selected_.insert(visible_[(size_t)i].id);
            }
        }
        primarySelected_ = id;
    }

    NotifySelectionChanged(before, beforePrimary);
    Invalidate();
}

Rect TreeView::Viewport() const {
    Rect visible = rect_;
    for (const Control* p = Parent(); p; p = p->Parent()) {
        const auto* scroll = dynamic_cast<const ScrollView*>(p);
        if (!scroll) continue;
        const Rect inContent = scroll->ViewportInContent();
        const float top = (std::max)(rect_.y, inContent.y);
        const float bottom = (std::min)(rect_.B(), inContent.B());
        visible = Rect(rect_.x, top, rect_.w, (std::max)(0.f, bottom - top));
        break;
    }
    return visible;
}

int TreeView::RowAtY(float y) const {
    const float local = y - rect_.y - pad_.t;
    if (local < 0.f) return -1;
    const int row = (int)std::floor(local / rowH_);
    return row >= 0 && row < (int)visible_.size() ? row : -1;
}

int TreeView::RowAt(const Point& p) const {
    if (!rect_.Contains(p)) return -1;
    const int row = RowAtY(p.y);
    if (row < 0) return -1;
    const Rect rowRect(rect_.x, rect_.y + pad_.t + row * rowH_, rect_.w, rowH_);
    return rowRect.Contains(p) ? row : -1;
}

Size TreeView::Measure(const Size& available, Renderer*) {
    const float width = available.w > 0.f ? available.w : lastW_;
    if (width > 0.f) lastW_ = width;
    RebuildMetrics();
    return Size{ available.w > 0.f ? available.w : lastW_, contentH_ };
}

void TreeView::Arrange(const Rect& r) {
    rect_ = r;
    if (r.w > 0.f) lastW_ = r.w;
    RebuildMetrics();
}

void TreeView::PaintChevron(DrawList& dl, float cx, float cy, bool expanded,
                            const Color& color) const {
    if (expanded) {
        dl.Line(Point(cx - 4.f, cy - 2.f), Point(cx, cy + 2.f), 1.4f, color);
        dl.Line(Point(cx, cy + 2.f), Point(cx + 4.f, cy - 2.f), 1.4f, color);
    } else {
        dl.Line(Point(cx - 2.f, cy - 4.f), Point(cx + 2.f, cy), 1.4f, color);
        dl.Line(Point(cx + 2.f, cy), Point(cx - 2.f, cy + 4.f), 1.4f, color);
    }
}

void TreeView::Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot&) {
    if (rect_.Empty() || visible_.empty()) return;
    const Rect viewport = Viewport();
    if (viewport.Empty()) return;

    const int first = (std::max)(0, (int)std::floor((viewport.y - rect_.y - pad_.t) / rowH_));
    const int last = (std::min)((int)visible_.size(),
                               (int)std::ceil((viewport.B() - rect_.y - pad_.t) / rowH_));
    firstVisible_ = (std::max)(0, first);
    lastVisible_ = (std::max)(firstVisible_, last);

    TextSpec spec = textSpec_;
    spec.family = Style().TextOf("font.family", textSpec_.family.c_str());
    spec.size = Style().Number("font.size", textSpec_.size);
    spec.weight = (int)Style().Number("font.weight", (float)textSpec_.weight);

    dl.PushClip(viewport);
    for (int i = firstVisible_; i < lastVisible_; ++i) {
        const VisibleNode& row = visible_[(size_t)i];
        const Node* node = Find(row.id);
        if (!node) continue;

        const Rect bounds(rect_.x + kRowInset, rect_.y + pad_.t + i * rowH_,
                          (std::max)(0.f, rect_.w - kRowInset * 2.f), rowH_);
        const bool selected = IsSelected(row.id);
        const bool hovered = hoverRow_ == i;
        if (selected || hovered) {
            Color fill = selected ? rowSelected_ : rowHover_;
            if (hovered && selected) fill = fill.Mix(rowHover_, 0.25f);
            dl.FillRound(bounds, 4.f, fill);
        }

        const float guideY = bounds.y + bounds.h * 0.5f;
        for (int depth = 0; depth < row.depth; ++depth) {
            const float x = rect_.x + pad_.l + depth * indent_ + kChevronSize * 0.5f;
            dl.Line(Point(x, bounds.y), Point(x, bounds.B()), 1.f, guideColor_);
        }
        const float slotX = rect_.x + pad_.l + row.depth * indent_;
        const float cx = slotX + kChevronSize * 0.5f;
        if (HasChildren(row.id)) {
            PaintChevron(dl, cx, guideY, node->expanded, chevronColor_);
            if (row.depth > 0)
                dl.Line(Point(cx - indent_ * 0.5f, guideY), Point(cx - 2.f, guideY),
                        1.f, guideColor_);
        }

        const float textX = slotX + kChevronSize + kTextGap;
        const float textW = (std::max)(0.f, bounds.R() - textX - 8.f);
        if (textW > 0.f) {
            const uint32_t handle = renderer.AddText(node->text, spec, textW);
            const Rect textBounds = renderer.TextBounds(handle);
            const float textY = bounds.y + (bounds.h - textBounds.h) * 0.5f;
            dl.Text(handle, Rect(textX, textY, textW, textBounds.h),
                    node->disabled ? disabledColor_ : textColor_);
        }
        if (dragging_ && dropRow_ == i) {
            dl.FillRound(Rect(bounds.x, bounds.B() - 2.f, bounds.w, 2.f), 1.f, dragColor_);
        }
    }
    dl.PopClip();
    DrawFocusRing(dl, 4.f, focusRing_);
}

Rect TreeView::DamageBounds(const Renderer&) const {
    return rect_;
}

bool TreeView::Tick(float) {
    return false;
}

void TreeView::OnPointerDown(const Point& p) {
    const int rowIndex = RowAt(p);
    if (rowIndex < 0) return;
    const VisibleNode& row = visible_[(size_t)rowIndex];
    if (IsNodeDisabled(row.id)) return;

    const float slotX = rect_.x + pad_.l + row.depth * indent_;
    const Rect chevron(slotX, rect_.y + pad_.t + rowIndex * rowH_,
                       kChevronSize, rowH_);
    if (HasChildren(row.id) && chevron.Contains(p)) {
        pressedRow_ = rowIndex;
        pressedChevron_ = true;
        dragCandidate_ = false;
        return;
    }

    const bool toggle = multiSelect_ && (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool range = multiSelect_ && (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    SetSelection(row.id, toggle, range);
    pressedRow_ = rowIndex;
    pressedChevron_ = false;
    dragCandidate_ = dragReorderEnabled_;
    dragStart_ = p;
    dragNode_ = row.id;
    SetStateBit(ControlState::Pressed, true);
}

void TreeView::OnPointerMove(const Point& p) {
    const int row = RowAt(p);
    if (dragCandidate_ && !dragging_) {
        const float dx = p.x - dragStart_.x;
        const float dy = p.y - dragStart_.y;
        if (std::sqrt(dx * dx + dy * dy) >= 4.f) {
            dragging_ = true;
            dragCandidate_ = false;
            dropRow_ = row;
            SetStateBit(ControlState::Dragging, true);
            Invalidate();
        }
    }
    if (dragging_) {
        if (row != dropRow_) {
            dropRow_ = row;
            Invalidate();
        }
        if (row != hoverRow_) {
            hoverRow_ = row;
            SetStateBit(ControlState::Hovered, row >= 0);
            Invalidate();
        }
        return;
    }
    if (row == hoverRow_) return;
    hoverRow_ = row;
    SetStateBit(ControlState::Hovered, row >= 0);
    Invalidate();
}

void TreeView::OnPointerUp(const Point& p) {
    if (dragging_) {
        const int row = RowAt(p);
        if (row >= 0 && row < (int)visible_.size() && visible_[(size_t)row].id != dragNode_)
            ReorderSibling(dragNode_, visible_[(size_t)row].id);
        dragging_ = false;
        dragCandidate_ = false;
        dragNode_ = -1;
        dropRow_ = -1;
        SetStateBit(ControlState::Dragging, false);
        SetStateBit(ControlState::Pressed, false);
        Invalidate();
        return;
    }
    if (pressedRow_ < 0 || pressedRow_ >= (int)visible_.size()) return;
    const int row = pressedRow_;
    const bool chevron = pressedChevron_;
    pressedRow_ = -1;
    pressedChevron_ = false;
    dragCandidate_ = false;
    dragNode_ = -1;
    SetStateBit(ControlState::Pressed, false);
    if (RowAt(p) != row) return;
    const NodeId id = visible_[(size_t)row].id;
    if (chevron) ToggleExpanded(id);
}

void TreeView::OnPointerLeave() {
    if (hoverRow_ >= 0) {
        hoverRow_ = -1;
        SetStateBit(ControlState::Hovered, false);
        Invalidate();
    }
    pressedRow_ = -1;
    pressedChevron_ = false;
    dragCandidate_ = false;
    dragging_ = false;
    dragNode_ = -1;
    dropRow_ = -1;
    SetStateBit(ControlState::Dragging, false);
    SetStateBit(ControlState::Pressed, false);
}

bool TreeView::OnWheel(const Point&, float) {
    return false;
}

void TreeView::SelectVisibleIndex(int index, bool toggle, bool range) {
    if (visible_.empty()) return;
    index = (std::max)(0, (std::min)(index, (int)visible_.size() - 1));
    SetSelection(visible_[(size_t)index].id, toggle, range);
    ScrollToNode(visible_[(size_t)index].id);
}

void TreeView::OnKeyDown(int vk) {
    if (visible_.empty() || Disabled()) return;
    int current = -1;
    for (size_t i = 0; i < visible_.size(); ++i) {
        if (visible_[i].id == primarySelected_) {
            current = (int)i;
            break;
        }
    }
    if (current < 0) current = 0;

    const Node* node = Find(visible_[(size_t)current].id);
    if (vk == VK_LEFT && node && HasChildren(node->id) && node->expanded) {
        SetExpanded(node->id, false);
        return;
    }
    if (vk == VK_LEFT && node && node->parent != kRoot) {
        SetSelected(node->parent);
        ScrollToNode(node->parent);
        return;
    }
    if (vk == VK_RIGHT && node && HasChildren(node->id)) {
        if (!node->expanded) {
            SetExpanded(node->id, true);
        } else if (current + 1 < (int)visible_.size()) {
            SelectVisibleIndex(current + 1, false, false);
        }
        return;
    }

    int next = current;
    const int page = (std::max)(1, lastVisible_ - firstVisible_ - 1);
    switch (vk) {
    case VK_UP:   --next; break;
    case VK_DOWN: ++next; break;
    case VK_HOME: next = 0; break;
    case VK_END:  next = (int)visible_.size() - 1; break;
    case VK_PRIOR: next -= page; break;
    case VK_NEXT:  next += page; break;
    default: return;
    }
    next = (std::max)(0, (std::min)(next, (int)visible_.size() - 1));
    const bool range = multiSelect_ && (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    SelectVisibleIndex(next, false, range);
}

void TreeView::OnActivate() {
    if (primarySelected_ < 0) return;
    if (HasChildren(primarySelected_)) {
        ToggleExpanded(primarySelected_);
    } else if (onActivate_) {
        onActivate_(primarySelected_);
    }
}

void TreeView::ScrollToNode(NodeId id) {
    for (size_t i = 0; i < visible_.size(); ++i) {
        if (visible_[i].id != id) continue;
        const float top = rect_.y + pad_.t + (float)i * rowH_;
        for (Control* p = Parent(); p; p = p->Parent()) {
            if (auto* scroll = dynamic_cast<ScrollView*>(p)) {
                const float localTop = top - scroll->Bounds().y;
                const float localBottom = localTop + rowH_;
                if (localTop < scroll->Offset())
                    scroll->ScrollToSmooth(localTop - 8.f);
                else if (localBottom > scroll->Offset() + scroll->ViewportHeight())
                    scroll->ScrollToSmooth(localBottom - scroll->ViewportHeight() + 8.f);
                return;
            }
        }
        return;
    }
}

void TreeView::OnStyleChanged() {
    const StyleSnapshot& style = Style();
    const bool dark = GetTheme() && GetTheme()->Dark();
    rowHover_ = style.ColorOf("tree.item.hover",
                              Color::Hex(dark ? 0x14FFFFFF : 0x0F000000));
    rowSelected_ = style.ColorOf("tree.item.selected",
                                 Color::Hex(dark ? 0x1FFFFFFF : 0x14000000));
    textColor_ = style.ColorOf("tree.item.fg",
                               Color::Hex(dark ? 0xFFFFFFFF : 0xFF1B1B1B));
    disabledColor_ = style.ColorOf("tree.item.fg.disabled",
                                   Color::Hex(dark ? 0xFF5C5C5C : 0xFFBDBDBD));
    chevronColor_ = style.ColorOf("tree.chevron", style.ColorOf("text.secondary",
                                                                  textColor_));
    guideColor_ = style.ColorOf("tree.guide",
                                Color::Hex(dark ? 0x28FFFFFF : 0x28000000));
    focusRing_ = style.ColorOf("focus.ring", textColor_);
    dragColor_ = style.ColorOf("tree.drag", style.ColorOf("item.accent", textColor_));
    rowH_ = style.Number("tree.item.height", rowH_);
    indent_ = style.Number("tree.indent", indent_);
    textSpec_.size = style.Number("tree.font.size", textSpec_.size);
    textSpec_.weight = (int)style.Number("tree.font.weight", (float)textSpec_.weight);
}

bool TreeView::ReorderSibling(NodeId dragged, NodeId target) {
    const Node* sourceNode = Find(dragged);
    const Node* targetNode = Find(target);
    if (!sourceNode || !targetNode || sourceNode->parent != targetNode->parent ||
        dragged == target)
        return false;

    std::vector<NodeId>* siblings = nullptr;
    if (sourceNode->parent == kRoot) {
        siblings = &children_.roots;
    } else {
        auto it = children_.byParent.find(sourceNode->parent);
        if (it != children_.byParent.end()) siblings = &it->second;
    }
    if (!siblings) return false;

    auto source = std::find(siblings->begin(), siblings->end(), dragged);
    auto destination = std::find(siblings->begin(), siblings->end(), target);
    if (source == siblings->end() || destination == siblings->end()) return false;

    const int oldIndex = (int)std::distance(siblings->begin(), source);
    int newIndex = (int)std::distance(siblings->begin(), destination);
    siblings->erase(source);
    if (oldIndex < newIndex) --newIndex;
    ++newIndex;  // drop on a row places the dragged item after that sibling
    newIndex = (std::min)(newIndex, (int)siblings->size());
    siblings->insert(siblings->begin() + newIndex, dragged);

    RebuildVisible();
    if (onReordered_) onReordered_(dragged, sourceNode->parent, newIndex);
    Invalidate();
    return true;
}

}  // namespace xgui
