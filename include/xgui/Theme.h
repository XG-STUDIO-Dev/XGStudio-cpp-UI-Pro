// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Export.h"
#include "xgui/Types.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace xgui {

enum class TokenType : uint8_t {
    Unknown = 0,
    Number,
    Color,
    Text,
    Bool,
};

// 数值越大优先级越高。
enum class Origin : uint8_t {
    None = 0,  // 无值
    Preset = 1,  // 设计语言预设包
    Xml = 2,  // 外部 xml 文件
    Code = 3,
};

struct TokenValue {
    TokenType type = TokenType::Unknown;
    double number = 0.0;
    bool boolean = false;
    Color color;
    std::wstring text;
};

using TokenTable = std::unordered_map<std::string, TokenValue>;

class Theme {
public:
    using WarnFn = std::function<void(const std::string&)>;

    Theme();
    ~Theme();

    Theme(const Theme&) = delete;
    Theme& operator=(const Theme&) = delete;

    void SetNumber(const char* name, double v, Origin o);
    void SetColor(const char* name, const Color& c, Origin o);
    void SetText(const char* name, const wchar_t* v, Origin o);
    void SetBool(const char* name, bool v, Origin o);
    void MergeFrom(const Theme& other, Origin from, Origin to);

    bool GetNumber(const std::string& name, float* out) const;
    bool GetColor(const std::string& name, Color* out) const;
    bool GetText(const std::string& name, std::wstring* out) const;
    bool GetBool(const std::string& name, bool* out) const;

    float Number(const std::string& name, float fallback) const;
    Color ColorOf(const std::string& name, const Color& fallback) const;
    std::wstring TextOf(const std::string& name, const wchar_t* fallback) const;
    bool BoolOf(const std::string& name, bool fallback) const;

    bool Has(const std::string& name) const;
    Origin OriginOf(const std::string& name) const;
    size_t Count() const { return slots_.size(); }

    void SetDark(bool dark);
    bool Dark() const { return dark_; }

    bool LoadXml(const std::string& utf8, std::string* err = nullptr, bool replace = true);
    bool LoadXmlFile(const wchar_t* path, std::string* err = nullptr);
    bool ReloadXml(std::string* err = nullptr);
    bool HasXmlSource() const { return !xmlPath_.empty(); }
    const std::wstring& XmlSource() const { return xmlPath_; }
    void ClearXml();

    uint32_t Version() const { return version_; }
    void SetWarnHandler(WarnFn fn) { warn_ = std::move(fn); }

    void ForEach(const std::function<void(const std::string&, Origin, const TokenValue&)>& fn) const;
    const TokenTable& Table() const;

private:
    struct Slot {
        // 每个来源一份值，互不覆盖，取值时取最高优先级的那份。
        TokenValue value[4];  // 下标即 Origin
        bool has[4] = { false, false, false, false };
        // <dark> 块：属于 xml 层，但只在 Theme::Dark() 为真时参与取值。
        TokenValue darkValue;
        bool hasDark = false;
    };

    struct TableCache {
        TokenTable table;
        uint32_t version = 0;
    };

    const TokenValue* Lookup(const std::string& name, Origin* origin) const;
    void Store(const std::string& name, const TokenValue& v, Origin o);
    void StoreDark(const std::string& name, const TokenValue& v);
    void WarnCodeShadowingXml(const std::string& name);
    void Rebuild() const;  // 重建扁平表（在版本变化后按需调用）
    const TokenTable& ResolvedTable() const;

    std::unordered_map<std::string, Slot> slots_;
    mutable std::shared_ptr<const TableCache> cache_;
    mutable uint32_t version_ = 1;
    bool dark_ = false;
    std::unordered_set<std::string> warned_;
    std::wstring xmlPath_;
    WarnFn warn_;

    friend class XmlParser;
    friend class StyleSnapshot;
};

XGUI_API bool ParseColor(const char* s, Color* out);

}
