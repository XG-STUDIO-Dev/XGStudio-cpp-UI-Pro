// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Materials/MicaAlt/MicaAlt.h"

namespace xgui {

MaterialSpec MicaAltSpec(bool dark) {
    MaterialSpec s;
    s.kind = MaterialKind::MicaAlt;
    s.tint = dark ? Color::Hex(0xFF202020) : Color::Hex(0xFFF3F3F3);
    s.tintOpacity = dark ? 0.82f : 0.75f;  // 比 Mica 淡一档，壁纸色更明显
    s.bakeWidth = 640.f;
    s.blurSigma = s.bakeWidth / 24.f;  // 与 Mica 同一条换算，见 Mica.cpp
    s.noiseOpacity = 0.02f;
    s.fallback = dark ? Color::Hex(0xFF272727) : Color::Hex(0xFFF9F9F9);
    return s;
}

}
