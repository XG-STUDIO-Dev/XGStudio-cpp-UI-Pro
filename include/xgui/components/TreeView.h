// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <functional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace xgui {

class TreeView : public Control {
public:
    using NodeId = int;

    struct Node {
        NodeId id = -1;
        NodeId parent = -1;
        std::wstring text;
        bool expanded = false;
        bool disabled = false;
    };

    struct VisibleNode {
        NodeId id = -1;
        int depth = 0;
    };

    TreeView();

    void SetNodes(std::vector<Node> nodes);
    const std::vector<Node>& Nodes() const { return nodes_; }
    const std::vector<VisibleNode>& VisibleNodes() const { return visible_; }

    bool SetExpanded(NodeId id, bool expanded);
    bool IsExpanded(NodeId id) const;
    bool ToggleExpanded(NodeId id);

    void SetRowHeight(float h);
    float RowHeight() const { return rowH_; }
    void SetIndent(float px);
    float Indent() const { return indent_; }
    void SetPadding(const Insets& in);
    const Insets& Padding() const { return pad_; }

    int VisibleCount() const { return (int)visible_.size(); }
    int FirstVisible() const { return firstVisible_; }
    int LastVisible() const { return lastVisible_; }
    float ContentHeight() const { return contentH_; }

    void SetMultiSelect(bool on);
    bool MultiSelect() const { return multiSelect_; }
    bool IsSelected(NodeId id) const { return selected_.find(id) != selected_.end(); }
    std::vector<NodeId> SelectedNodes() const;
    void SetSelected(NodeId id);
    void SetSelection(NodeId id, bool toggle = false, bool range = false);
    NodeId Selected() const { return primarySelected_; }

    void SetDragReorderEnabled(bool on);
    bool DragReorderEnabled() const { return dragReorderEnabled_; }
    // 回调参数依次为：移动节点 id、新的父节点 id（根为 -1）、兄弟序号。
    void SetOnReordered(std::function<void(NodeId, NodeId, int)> f) {
        onReordered_ = std::move(f);
    }
    void SetOnSelectionChanged(std::function<void(const std::vector<NodeId>&)> f) {
        onSelectionChanged_ = std::move(f);
    }
    void SetOnActivate(std::function<void(NodeId)> f) { onActivate_ = std::move(f); }
    void SetOnExpandedChanged(std::function<void(NodeId, bool)> f) {
        onExpandedChanged_ = std::move(f);
    }

    void ScrollToNode(NodeId id);

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    Rect DamageBounds(const Renderer& renderer) const override;

    bool Interactive() const override { return true; }
    int CursorKind() const override { return hoverRow_ >= 0 ? 1 : 0; }
    bool Tick(float dt) override;
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerLeave() override;
    bool OnWheel(const Point& p, float delta) override;
    void OnKeyDown(int vk) override;
    void OnActivate() override;
    void OnStyleChanged() override;

private:
    struct ChildIndex {
        std::vector<NodeId> roots;
        std::unordered_map<NodeId, std::vector<NodeId>> byParent;
    };

    void RebuildIndex();
    void RebuildVisible();
    void AppendVisible(NodeId parent, int depth, std::set<NodeId>* path);
    void RebuildMetrics();
    void NotifyScrollView();
    Rect Viewport() const;
    int RowAt(const Point& p) const;
    int RowAtY(float y) const;
    bool IsNodeDisabled(NodeId id) const;
    bool HasChildren(NodeId id) const;
    const Node* Find(NodeId id) const;
    Node* Find(NodeId id);
    void SyncSelection();
    void NotifySelectionChanged(const std::set<NodeId>& before, NodeId beforePrimary);
    void SelectVisibleIndex(int index, bool toggle, bool range);
    void PaintChevron(DrawList& dl, float cx, float cy, bool expanded, const Color& color) const;
    bool ReorderSibling(NodeId dragged, NodeId target);

    std::vector<Node> nodes_;
    std::unordered_map<NodeId, size_t> nodeIndex_;
    ChildIndex children_;
    std::vector<VisibleNode> visible_;

    float rowH_ = 36.f;
    float indent_ = 20.f;
    Insets pad_{};
    float contentH_ = 0.f;
    float lastW_ = 0.f;
    int firstVisible_ = 0;
    int lastVisible_ = 0;

    std::set<NodeId> selected_;
    NodeId primarySelected_ = -1;
    NodeId selectionAnchor_ = -1;
    bool multiSelect_ = false;

    int hoverRow_ = -1;
    int pressedRow_ = -1;
    bool pressedChevron_ = false;
    bool dragReorderEnabled_ = false;
    bool dragCandidate_ = false;
    bool dragging_ = false;
    NodeId dragNode_ = -1;
    int dropRow_ = -1;
    Point dragStart_{};

    TextSpec textSpec_;
    Color rowHover_;
    Color rowSelected_;
    Color textColor_;
    Color disabledColor_;
    Color chevronColor_;
    Color guideColor_;
    Color focusRing_;
    Color dragColor_;

    std::function<void(const std::vector<NodeId>&)> onSelectionChanged_;
    std::function<void(NodeId)> onActivate_;
    std::function<void(NodeId, bool)> onExpandedChanged_;
    std::function<void(NodeId, NodeId, int)> onReordered_;
};

}  // namespace xgui
