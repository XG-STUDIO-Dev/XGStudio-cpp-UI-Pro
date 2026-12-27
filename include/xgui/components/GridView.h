// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <utility>
#include <vector>

namespace xgui {

class GridView : public Control {
public:
    using Creator = std::function<Control*(int index)>;
    using Binder = std::function<void(int index, Control* item)>;
    using Releaser = std::function<void(int index, Control* item)>;
    using KindOf = std::function<int(int index)>;

    GridView();

    void SetItemCount(int n);
    int ItemCount() const { return count_; }

    void SetCreator(Creator f) { creator_ = std::move(f); }
    void SetBinder(Binder f) { binder_ = std::move(f); }
    void SetReleaser(Releaser f) { releaser_ = std::move(f); }
    void SetKindProvider(KindOf f) { kindOf_ = std::move(f); }

    void SetCellSize(float w, float h);
    float CellWidth() const { return cellW_; }
    float CellHeight() const { return cellH_; }

    void SetGap(float g) { SetGap(g, g); }
    void SetGap(float x, float y);
    float GapX() const { return gapX_; }
    float GapY() const { return gapY_; }

    void SetPadding(const Insets& in);
    const Insets& Padding() const { return pad_; }

    int ColumnCount() const { return columns_; }
    int RowCount() const { return rows_; }
    float ContentHeight() const { return contentH_; }
    int LiveCount() const { return (int)instances_.size() - (int)pool_.size(); }
    int FirstVisibleRow() const { return firstRow_; }
    int LastVisibleRow() const { return lastRow_; }

    void SetSelected(int index);
    int Selected() const { return selected_; }
    void SetMultiSelect(bool on);
    bool MultiSelect() const { return multiSelect_; }
    bool IsSelected(int index) const { return selectedItems_.find(index) != selectedItems_.end(); }
    std::vector<int> SelectedItems() const;
    // toggle 用于 Ctrl 选择，range 用于 Shift 选择。
    void SetSelection(int index, bool toggle = false, bool range = false);
    void SetOnSelectionChanged(std::function<void(int)> f) {
        onSelectionChanged_ = std::move(f);
    }

    void ScrollToIndex(int index);

    Size Measure(const Size& available, Renderer* renderer) override;
    void Arrange(const Rect& r) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    Rect DamageBounds(const Renderer& renderer) const override;

    bool Interactive() const override { return true; }
    int CursorKind() const override { return hoverChild_ ? 1 : 0; }
    bool Tick(float dt) override;
    void OnPointerDown(const Point& p) override;
    void OnPointerMove(const Point& p) override;
    void OnPointerUp(const Point& p) override;
    void OnPointerLeave() override;
    bool OnWheel(const Point& p, float delta) override;
    void OnKeyDown(int vk) override;
    void OnActivate() override;

private:
    struct Instance {
        Control* c = nullptr;
        int kind = 0;
        int index = -1;  // -1 = 在池里
    };

    void RebuildLayout(float width);
    void NotifyScrollView();
    Rect Viewport() const;
    int IndexAt(const Point& p) const;
    Control* TakeFromPool(int kind);
    void ReturnToPool(size_t slot);
    Control* EnsureItem(int index, Renderer* renderer);
    Control* HitChild(const Point& p) const;
    void LayoutWindow(Renderer* renderer);
    void SyncSelectionState();
    void NotifySelectionChanged(const std::set<int>& before, int beforePrimary);

    int count_ = 0;
    int columns_ = 1;
    int rows_ = 0;
    float cellW_ = 160.f;
    float cellH_ = 120.f;
    float gapX_ = 12.f;
    float gapY_ = 12.f;
    float contentH_ = 0.f;
    float lastW_ = 0.f;
    Insets pad_{};

    Creator creator_;
    Binder binder_;
    Releaser releaser_;
    KindOf kindOf_;
    std::function<void(int)> onSelectionChanged_;

    int selected_ = -1;
    int selectionAnchor_ = -1;
    bool multiSelect_ = false;
    std::set<int> selectedItems_;
    int firstRow_ = 0;
    int lastRow_ = 0;

    std::vector<std::unique_ptr<Control>> owned_;
    std::vector<Instance> instances_;
    std::vector<size_t> pool_;
    std::map<int, size_t> live_;

    Control* hoverChild_ = nullptr;
    Control* pressedChild_ = nullptr;
};

}  // namespace xgui
