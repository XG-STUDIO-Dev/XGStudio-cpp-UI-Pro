// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>

namespace xgui {

enum class TypeRole {
    Caption2 = 0,
    Caption2Strong,
    Caption1,
    Caption1Strong,
    Caption1Stronger,
    Body1,
    Body1Strong,
    Body1Stronger,
    Subtitle2,
    Subtitle2Stronger,
    Subtitle1,
    Title3,
    Title2,
    Title1,
    LargeTitle,
    Display,
    Count
};

struct TypeStyle {
    float size = 14.f;  // 字号，DIP
    float line = 20.f;  // 行高，DIP
    int weight = 400;  // 400 / 600 / 700
};

TypeStyle TypeStyleFor(TypeRole role);

const char* TypeRoleKey(TypeRole role);
const char* TypeRoleName(TypeRole role);  // 用于日志

TypeRole TypeRoleFromName(const std::wstring& name);  // 不认识返回 Body1

}
