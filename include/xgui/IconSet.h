// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Export.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace xgui {

class IconSet {
public:
    bool LoadJson(const std::wstring& path);
    bool LoadJsonFilled(const std::wstring& path);

    bool Loaded() const { return loaded_; }
    bool LoadedFilled() const { return loadedFilled_; }
    size_t Count() const { return map_.size(); }
    size_t CountFilled() const { return filled_.size(); }

    bool Glyph(const std::wstring& name, uint32_t* codepoint, bool filled = false) const;

    // 排好序的名字表（首次调用时构建）。图标画廊靠它枚举，不关心加载顺序。
    const std::vector<std::wstring>& Names() const;

private:
    std::unordered_map<std::wstring, uint32_t> map_;
    std::unordered_map<std::wstring, uint32_t> filled_;
    mutable std::vector<std::wstring> names_;
    mutable bool namesBuilt_ = false;
    bool loaded_ = false;
    bool loadedFilled_ = false;
};

}
