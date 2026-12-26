// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Materials/Material.h"

namespace xgui {

MaterialSpec MicaSpec(bool dark);

MaterialSpec MicaFallbackSpec(bool dark, const Color& desktopColor);

}
