// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/ShadowTypes.h"

namespace xgui {

ShadowSpec Elevation(float n, bool dark = false);

// 彩色表面：同样档位，但按表面亮度重算不透明度，避免"白底上阴影看不出来、
// 深色底上阴影糊成一片"。规范用 luminosity equation 定 key / ambient 两档。
ShadowSpec ElevationOnSurface(float n, const Color& surface, bool dark = false);

float SurfaceLuminance(const Color& c);

float ShadowOpacityKey(float luminance);
float ShadowOpacityAmbient(float luminance);

}
