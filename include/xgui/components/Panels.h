// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Panel.h"

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace xgui {

class Grid : public Panel {
public:
    Grid();

    // 每次调用整份替换。空字符串等于"全 auto"退化成 StackPanel 的效果
    void SetColumns(const std::string& spec);
    void SetRows(const std::string& spec);
    void SetCell(Control* c, int row, int col, int rowSpan = 1, int colSpan = 1);
    // 子控件是否占满整个格子。默认 true（XAML 的 Stretch）；设成 false 就按
    // 它自己的期望尺寸摆在格子左上角 —— 按钮、标签这类不该被拉成整行宽。
    void SetCellStretch(Control* c, bool on) {
        if (!c) return;
        if (on) noStretch_.erase(c);
        else noStretch_.insert(c);
        Invalidate();
    }
    void SetGap(float h, float v) {
        gapH_ = h;
        gapV_ = v;
        Invalidate();
    }
    void SetColumnSize(int i, float minW, float maxW);
    void SetRowSize(int i, float minH, float maxH);

    int ColumnCount() const { return (int)cols_.size(); }
    int RowCount() const { return (int)rows_.size(); }
    float ColumnWidth(int i) const {
        return i >= 0 && i < (int)cols_.size() ? cols_[(size_t)i].actual : 0.f;
    }
    float RowHeight(int i) const {
        return i >= 0 && i < (int)rows_.size() ? rows_[(size_t)i].actual : 0.f;
    }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;

private:
    enum class TrackKind { Pixel, Auto, Star };
    struct Track {
        TrackKind kind = TrackKind::Auto;
        float value = 1.f;  // Pixel: DIP / Star: 权重
        float actual = 0.f;  // 上一次解出来的尺寸
        float minV = 0.f;  // 最小尺寸（0 = 不限）
        float maxV = 0.f;  // 最大尺寸（<= 0 = 不限）
    };
    struct Cell {
        int row = 0, col = 0, rowSpan = 1, colSpan = 1;
    };

    static std::vector<Track> Parse(const std::string& spec);
    void SolveAxis(std::vector<Track>& tracks, float available, bool horizontal);

    std::vector<Track> cols_;
    std::vector<Track> rows_;
    std::unordered_map<Control*, Cell> cells_;
    std::unordered_set<Control*> noStretch_;
    float gapH_ = 0.f;
    float gapV_ = 0.f;
};

class WrapPanel : public Panel {
public:
    enum class Orientation { Horizontal, Vertical };

    WrapPanel();

    void SetOrientation(Orientation o) {
        orient_ = o;
        Invalidate();
    }
    void SetGap(float h, float v) {
        gapH_ = h;
        gapV_ = v;
        Invalidate();
    }
    void SetItemWidth(float w) {
        itemW_ = w;
        Invalidate();
    }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;

private:
    Orientation orient_ = Orientation::Horizontal;
    float gapH_ = 8.f;
    float gapV_ = 8.f;
    float itemW_ = 0.f;
};

class Canvas : public Panel {
public:
    Canvas();

    void SetPosition(Control* c, float left, float top);
    void SetLeft(Control* c, float v);
    void SetTop(Control* c, float v);
    float LeftOf(Control* c) const;
    float TopOf(Control* c) const;

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;

private:
    struct Pos {
        float left = 0.f;
        float top = 0.f;
    };
    std::unordered_map<Control*, Pos> pos_;
};

class Viewbox : public Panel {
public:
    enum class Stretch { None, Fill, Uniform, UniformToFill };

    Viewbox();

    void SetStretch(Stretch s) {
        stretch_ = s;
        Invalidate();
    }
    Stretch StretchMode() const { return stretch_; }
    float ScaleX() const { return scaleX_; }
    float ScaleY() const { return scaleY_; }
    Size NaturalSize() const { return Size{ natural_.w, natural_.h }; }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    Rect DamageBounds(const Renderer& renderer) const override;
    bool Interactive() const override { return false; }

private:
    Stretch stretch_ = Stretch::Uniform;
    float scaleX_ = 1.f;
    float scaleY_ = 1.f;
    Rect natural_;  // 子控件按原始尺寸占的矩形，原点固定在 0,0
};

class MasonryPanel : public Panel {
public:
    MasonryPanel();

    void SetColumnWidth(float w) {
        colW_ = w;
        Invalidate();
    }
    void SetColumns(int n) {
        columns_ = n;
        Invalidate();
    }
    void SetGap(float h, float v) {
        gapH_ = h;
        gapV_ = v;
        Invalidate();
    }
    int ActualColumns() const { return lastCols_; }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;

private:
    int ColsFor(float availW) const;
    float ColumnWidthFor(float availW, int cols) const;

    float colW_ = 0.f;
    int columns_ = 0;
    float gapH_ = 12.f;
    float gapV_ = 12.f;
    int lastCols_ = 1;
};

class FlexPanel : public Panel {
public:
    enum class Direction { Row, Column };
    enum class Wrap { NoWrap, Wrap };
    enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
    enum class Align { Start, Center, End, Stretch };

    FlexPanel();

    void SetDirection(Direction d) {
        dir_ = d;
        Invalidate();
    }
    void SetWrap(Wrap w) {
        wrap_ = w;
        Invalidate();
    }
    void SetJustify(Justify j) {
        justify_ = j;
        Invalidate();
    }
    void SetAlign(Align a) {
        align_ = a;
        Invalidate();
    }
    void SetGap(float main, float cross) {
        gapMain_ = main;
        gapCross_ = cross;
        Invalidate();
    }
    void SetGrow(Control* c, float g) {
        if (c) grow_[c] = (std::max)(0.f, g);
        Invalidate();
    }
    void SetBasis(Control* c, float v) {
        if (c) basis_[c] = v;
        Invalidate();
    }

protected:
    Size MeasureCore(const Size& available, Renderer* renderer) override;
    void ArrangeCore(const Rect& inner) override;

private:
    struct Item {
        Control* c = nullptr;
        float main = 0.f;  // 主轴尺寸（含 basis 覆盖）
        float cross = 0.f;  // 交叉轴尺寸
        float grow = 0.f;
    };
    struct Line {
        std::vector<Item> items;
        float mainSum = 0.f;
        float crossMax = 0.f;
    };

    // 按主/交叉轴切行，Measure 与 Arrange 共用同一套规则
    void BuildLines(float availMain, Renderer* renderer);
    void MeasureOne(Control* c, Renderer* renderer);

    Direction dir_ = Direction::Row;
    Wrap wrap_ = Wrap::NoWrap;
    Justify justify_ = Justify::Start;
    Align align_ = Align::Stretch;
    float gapMain_ = 8.f;
    float gapCross_ = 8.f;
    std::unordered_map<Control*, float> grow_;
    std::unordered_map<Control*, float> basis_;
    std::vector<Line> lines_;
};

}
