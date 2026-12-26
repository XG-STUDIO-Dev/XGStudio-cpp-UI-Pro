// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Materials/Material.h"

namespace xgui {

MaterialSpec AcrylicSpec(bool dark);

// 无模糊变体：模糊不可得（远程桌面、老显卡）或单帧材质块过多时退到这条。
MaterialSpec AcrylicPlainSpec(bool dark);

}
