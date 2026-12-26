// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Materials/Acrylic/Acrylic.h"

#include "xgui/Renderer.h"

#include "d3d/RenderCore.h"

#include <cmath>

namespace xgui {

MaterialSpec AcrylicSpec(bool dark) {
    MaterialSpec s;
    s.kind = MaterialKind::Acrylic;
    s.tint = dark ? Color::Hex(0xFF2C2C2C) : Color::Hex(0xFFFCFCFC);
    s.tintOpacity = dark ? 0.72f : 0.55f;
    s.blurSigma = 28.f;
    s.noiseOpacity = 0.02f;
    s.fallback = dark ? Color::Hex(0xFF2C2C2C) : Color::Hex(0xFFF9F9F9);
    return s;
}

MaterialSpec AcrylicPlainSpec(bool dark) {
    MaterialSpec s = AcrylicSpec(dark);
    s.blurSigma = 0.f;  // 只叠色，不糊
    return s;
}

bool Renderer::BakeAcrylic(const MaterialSpec& spec, const Rect& area) {
    if (!core_ || !core_->Ready()) return false;
    ID3D11ShaderResourceView* scene = core_->SceneSRV();
    if (!scene) return false;

    const float scale = Scale() > 0.f ? Scale() : 1.f;
    const float sigma = (std::max)(0.f, spec.blurSigma * scale);
    (void)area;

    if (!core_->BakeMaterialPass(scene, pxW_, pxH_, sigma, true)) return false;
    acrylicRegion_ = ClientRect();
    return true;
}

}
