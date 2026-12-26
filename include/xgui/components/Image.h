// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Control.h"
#include "xgui/Renderer.h"

#include <string>

namespace xgui {

class Border : public Control {
public:
    Border();

    void SetBackground(const Color& c) { bg_ = c; bgFromToken_ = false; }
    void SetStroke(const Color& c) { stroke_ = c; strokeFromToken_ = false; }
    void SetStrokeThickness(float px) { thickness_ = px; }
    void SetRadius(float px) { radius_ = px; }
    void SetPadding(float h, float v) { padH_ = h; padV_ = v; }
    float PaddingH() const { return padH_; }
    float PaddingV() const { return padV_; }
    Rect ContentRect() const {
        return Rect(rect_.x + padH_ + thickness_, rect_.y + padV_ + thickness_,
                    (std::max)(0.f, rect_.w - (padH_ + thickness_) * 2.f),
                    (std::max)(0.f, rect_.h - (padV_ + thickness_) * 2.f));
    }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

private:
    Color bg_, stroke_;
    bool bgFromToken_ = true, strokeFromToken_ = true;
    float thickness_ = 1.f;
    float radius_ = 4.f;
    float padH_ = 12.f;
    float padV_ = 12.f;
};

class Image : public Control {
public:
    enum class Stretch { None, Fill, Uniform, UniformToFill };

    Image();

    void SetSource(std::wstring path);
    const std::wstring& Source() const { return path_; }
    void SetStretch(Stretch s) { stretch_ = s; }
    void SetRadius(float px) { radius_ = px; }
    void SetHandle(uint32_t handle) { handle_ = handle; }

    Size Measure(const Size& available, Renderer* renderer) override;
    void Paint(Renderer& renderer, DrawList& dl, const StyleSnapshot& style) override;
    void OnStyleChanged() override;

private:
    std::wstring path_;
    uint32_t handle_ = 0xFFFFFFFFu;
    bool tried_ = false;
    Stretch stretch_ = Stretch::Uniform;
    float radius_ = 4.f;
    Color placeholderBg_, placeholderFg_;
    float imgW_ = 0.f, imgH_ = 0.f;
    uint32_t placeholderGlyph_ = 0;
    std::wstring iconFile_;
};

}
