// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Types.h"

namespace xgui {
namespace gap {

constexpr float None = 0.f;
constexpr float XXSmall = 2.f;  // 图标与文字的缝
constexpr float XSmall = 4.f;  // 紧凑控件内部
constexpr float Small = 8.f;  // 控件之间
constexpr float Medium = 12.f;  // 卡片内部
constexpr float Large = 16.f;  // 卡片之间、段落之间
constexpr float XLarge = 24.f;  // 区块之间
constexpr float XXLarge = 32.f;  // 页面边距

inline Insets PadSmall() { return Insets(Small); }
inline Insets PadMedium() { return Insets(Medium); }
inline Insets PadLarge() { return Insets(Large); }

}
}
