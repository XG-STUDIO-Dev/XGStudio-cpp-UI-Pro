// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Export.h"
#include "xgui/Theme.h"

#include <memory>
#include <string>

namespace xgui {

class StyleSnapshot {
public:
    StyleSnapshot() = default;
    StyleSnapshot(const Theme* theme, std::string prefix, uint32_t version);

    bool Valid() const { return table_ != nullptr; }
    uint32_t Version() const { return version_; }
    const std::string& Prefix() const { return prefix_; }

    bool HasKey(const std::string& key) const { return Find(key) != nullptr; }

    float Number(const std::string& key, float fallback) const;
    Color ColorOf(const std::string& key, const Color& fallback) const;
    std::wstring TextOf(const std::string& key, const wchar_t* fallback) const;
    bool BoolOf(const std::string& key, bool fallback) const;

private:
    const TokenValue* Find(const std::string& key) const;

    std::shared_ptr<const TokenTable> table_;
    std::string prefix_;
    uint32_t version_ = 0;
};

}
