// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Renderer.h"

#include <dwrite_1.h>
#include <dwrite_3.h>

namespace xgui {

bool Renderer::LoadFontFile(const std::wstring& path) {
    if (!dwrite_) return false;

    Microsoft::WRL::ComPtr<IDWriteFactory5> f5;
    if (FAILED(dwrite_.As(&f5)) || !f5) return false;

    Microsoft::WRL::ComPtr<IDWriteFontSetBuilder1> builder;
    if (FAILED(f5->CreateFontSetBuilder(&builder)) || !builder) return false;

    // builder1 只吃 IDWriteFontFile*，路径版在 builder2 上，这里自己开文件引用
    Microsoft::WRL::ComPtr<IDWriteFontFile> file;
    if (FAILED(f5->CreateFontFileReference(path.c_str(), nullptr, &file))) return false;
    if (FAILED(builder->AddFontFile(file.Get())) || !builder) return false;

    Microsoft::WRL::ComPtr<IDWriteFontSet> set;
    if (FAILED(builder->CreateFontSet(&set)) || !set) return false;

    Microsoft::WRL::ComPtr<IDWriteFontCollection1> coll1;
    if (FAILED(f5->CreateFontCollectionFromFontSet(set.Get(), &coll1)) || !coll1) return false;

    std::wstring family;
    Microsoft::WRL::ComPtr<IDWriteFontFamily> fam;
    if (SUCCEEDED(coll1->GetFontFamily(0, &fam)) && fam) {
        Microsoft::WRL::ComPtr<IDWriteLocalizedStrings> names;
        if (SUCCEEDED(fam->GetFamilyNames(&names)) && names) {
            UINT32 index = 0, len = 0;
            BOOL exists = FALSE;
            names->FindLocaleName(L"en-us", &index, &exists);
            if (!exists) index = 0;
            if (SUCCEEDED(names->GetStringLength(index, &len)) && len < 128) {
                wchar_t buf[128] = {};
                if (SUCCEEDED(names->GetString(index, buf, len + 1))) family = buf;
            }
        }
    }
    if (family.empty()) return false;

    // 同一个文件重复挂：直接覆盖，避免集合越堆越多
    fontFileFamilies_[path] = family;
    for (PrivateFont& pf : privateFonts_) {
        if (pf.family == family) {
            pf.coll = coll1;
            privateFamily_ = family;
            formats_.clear();
            return true;
        }
    }
    privateFonts_.push_back(PrivateFont{ family, coll1 });
    privateFamily_ = family;
    formats_.clear();  // 族名可能撞上系统字体，缓存必须重来
    return true;
}

const std::wstring& Renderer::FamilyOfFile(const std::wstring& path) const {
    static const std::wstring kEmpty;
    auto it = fontFileFamilies_.find(path);
    return it == fontFileFamilies_.end() ? kEmpty : it->second;
}

bool Renderer::IsPrivateFamily(const std::wstring& family) const {
    for (const PrivateFont& pf : privateFonts_)
        if (pf.family == family) return true;
    return false;
}

namespace {

// 文本长度不靠 DWRITE_TEXT_METRICS（它没有 length 字段），
// 从缓存的 key 里剖：格式描述 + '\x1F' + 正文。
std::wstring FormatKey(const TextSpec& s) {
    wchar_t buf[160];
    swprintf_s(buf, L"%s|%.2f|%d|%d|%.2f|%.2f|%d",
               s.family.c_str(), s.size, s.weight, s.wrap ? 1 : 0,
               s.lineHeight, s.letterSpacing, s.align);
    return buf;
}

}

IDWriteTextFormat* Renderer::Format(const TextSpec& spec) {
    std::wstring key = FormatKey(spec);
    auto it = formats_.find(key);
    if (it != formats_.end()) return it->second.Get();

    IDWriteFontCollection* coll = nullptr;
    for (const PrivateFont& pf : privateFonts_) {
        if (pf.family == spec.family) { coll = pf.coll.Get(); break; }
    }

    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmt;
    if (FAILED(dwrite_->CreateTextFormat(spec.family.c_str(), coll,
                                         (DWRITE_FONT_WEIGHT)spec.weight,
                                         DWRITE_FONT_STYLE_NORMAL,
                                         DWRITE_FONT_STRETCH_NORMAL,
                                         spec.size, L"", &fmt)))
        return nullptr;

    fmt->SetWordWrapping(spec.wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    switch (spec.align) {
    case 1: fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER); break;
    case 2: fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING); break;
    default: fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING); break;
    }
    if (spec.lineHeight > 0.f) {
        // 行高固定时，基线按字体自身的 ascent/descent 算，让字形在行盒里居中。
        // 兜底才是 0.75 行高（图标字体、字体族名查不到的情况下）。
        float baseline = spec.lineHeight * 0.75f;
        IDWriteFontCollection* fc = coll;
        if (!fc) {
            if (!systemColl_) dwrite_->GetSystemFontCollection(&systemColl_);
            fc = systemColl_.Get();
        }
        if (fc) {
            UINT32 idx = 0;
            BOOL exists = FALSE;
            if (FAILED(fc->FindFamilyName(spec.family.c_str(), &idx, &exists)) || !exists)
                idx = 0, exists = FALSE;
            Microsoft::WRL::ComPtr<IDWriteFontFamily> family;
            if (SUCCEEDED(fc->GetFontFamily(idx, &family))) {
                Microsoft::WRL::ComPtr<IDWriteFont> font;
                if (SUCCEEDED(family->GetFirstMatchingFont((DWRITE_FONT_WEIGHT)spec.weight,
                                                           DWRITE_FONT_STRETCH_NORMAL,
                                                           DWRITE_FONT_STYLE_NORMAL, &font))) {
                    DWRITE_FONT_METRICS fm = {};
                    font->GetMetrics(&fm);
                    if (fm.designUnitsPerEm) {
                        float k = spec.size / (float)fm.designUnitsPerEm;
                        float asc = fm.ascent * k, desc = fm.descent * k;
                        if (asc > 0.f && asc + desc < spec.lineHeight - 1.f)
                            baseline = asc + (spec.lineHeight - asc - desc) * 0.5f;
                    }
                }
            }
        }
        fmt->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, spec.lineHeight, baseline);
    }

    auto& slot = formats_[key];
    slot = fmt;
    return slot.Get();
}

namespace {

constexpr size_t kTextCacheLimit = 4096;
constexpr size_t kTextEvictBatch = 256;
// 单帧新增极多文本（或只测不画）时的兜底上限，避免缓存无限涨。
constexpr size_t kTextCacheHardLimit = 8192;

}

void Renderer::EvictTextBatch(bool protectCurrentFrame) {
    size_t removed = 0;
    auto it = textLru_.begin();
    while (it != textLru_.end() && removed < kTextEvictBatch) {
        auto cur = it++;
        auto eit = textEntries_.find(*cur);
        if (eit == textEntries_.end()) {
            textLru_.erase(cur);
            continue;
        }
        if (protectCurrentFrame && eit->second.lastUsed == textFrame_) continue;
        textIds_.erase(eit->second.key);
        textEntries_.erase(eit);
        textLru_.erase(cur);
        ++removed;
    }
    if (removed) ++textEpoch_;
}

void Renderer::TrimTextCache() {
    while (textEntries_.size() > kTextCacheLimit) {
        const size_t before = textEntries_.size();
        EvictTextBatch(false);
        if (textEntries_.size() == before) break;
    }
}

uint32_t Renderer::AddText(const std::wstring& text, const TextSpec& spec, float maxWidth) {
    wchar_t buf[192];
    swprintf_s(buf, L"%s|%.2f|%d|%d|%.2f|%.2f|%d|%.2f|%d",
               spec.family.c_str(), spec.size, spec.weight, spec.wrap ? 1 : 0,
               spec.lineHeight, spec.letterSpacing, spec.align, maxWidth, spec.ellipsis ? 1 : 0);
    std::wstring key(buf);
    key.push_back(L'\x1F');
    key.append(text);

    auto hit = textIds_.find(key);
    if (hit != textIds_.end()) {
        auto eit = textEntries_.find(hit->second);
        if (eit != textEntries_.end()) {
            eit->second.lastUsed = textFrame_;
            textLru_.splice(textLru_.end(), textLru_, eit->second.lru);
            return hit->second;
        }
        textIds_.erase(hit);
    }

    if (textEntries_.size() >= kTextCacheHardLimit) {
        EvictTextBatch(true);
        if (textEntries_.size() >= kTextCacheHardLimit) EvictTextBatch(false);
    }

    IDWriteTextFormat* fmt = Format(spec);
    if (!fmt) return 0xFFFFFFFFu;

    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
    if (FAILED(dwrite_->CreateTextLayout(text.c_str(), (UINT32)text.size(), fmt,
                                         maxWidth, 1e6f, &layout)))
        return 0;
    if (spec.ellipsis) {
        // 单行省略：DirectWrite 的 trimming 只在"放不下"时生效，
        // 正好对上 TextBlock 的 TextTrimming=CharacterEllipsis
        Microsoft::WRL::ComPtr<IDWriteInlineObject> sign;
        if (SUCCEEDED(dwrite_->CreateEllipsisTrimmingSign(fmt, &sign))) {
            DWRITE_TRIMMING tr = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
            layout->SetTrimming(&tr, sign.Get());
        }
    }
    if (spec.letterSpacing != 0.f) {
        Microsoft::WRL::ComPtr<IDWriteTextLayout1> l1;
        if (SUCCEEDED(layout.As(&l1)) && l1) {
            DWRITE_TEXT_RANGE range = { 0, (UINT32)text.size() };
            l1->SetCharacterSpacing(0.f, 0.f, spec.letterSpacing, range);
        }
    }

    // 句柄单调递增，不再复用旧号；0 和 0xFFFFFFFF 留给控件当"没有文字"。
    uint32_t id = nextTextId_++;
    if (id == 0 || id == 0xFFFFFFFFu) id = nextTextId_++;
    textIds_[key] = id;

    TextEntry entry;
    entry.key = std::move(key);
    entry.layout = std::move(layout);
    entry.textLen = (int)text.size();
    entry.lastUsed = textFrame_;
    textLru_.push_back(id);
    entry.lru = std::prev(textLru_.end());
    textEntries_.emplace(id, std::move(entry));
    return id;
}

IDWriteTextLayout* Renderer::LayoutOf(uint32_t handle) const {
    auto it = textEntries_.find(handle);
    return it == textEntries_.end() ? nullptr : it->second.layout.Get();
}

bool Renderer::HasFontFamily(const wchar_t* family) const {
    if (!dwrite_ || !family) return false;
    IDWriteFontCollection* collection = nullptr;
    if (FAILED(dwrite_->GetSystemFontCollection(&collection, FALSE)) || !collection) return false;
    UINT32 index = 0;
    BOOL exists = FALSE;
    collection->FindFamilyName(family, &index, &exists);
    collection->Release();
    return exists != FALSE;
}

Rect Renderer::TextBounds(uint32_t handle) const {
    auto it = textEntries_.find(handle);
    if (it == textEntries_.end() || !it->second.layout) return Rect();
    DWRITE_TEXT_METRICS m = {};
    it->second.layout->GetMetrics(&m);

    float w = m.widthIncludingTrailingWhitespace;
    if (m.lineCount == 1) {
        const int len = it->second.textLen;
        if (len == 0) {
            w = 0.f;
        } else {
            DWRITE_HIT_TEST_METRICS hm = {};
            float px = 0.f, py = 0.f;
            if (SUCCEEDED(it->second.layout->HitTestTextPosition((UINT32)(len - 1), TRUE, &px, &py, &hm)))
                w = px - m.left;  // px 含对齐产生的左偏移，减掉才是文字本身宽度
        }
    }
    return Rect(0.f, 0.f, w, m.height);
}

float Renderer::TextCaretX(uint32_t handle, int index) const {
    auto it = textEntries_.find(handle);
    if (it == textEntries_.end() || !it->second.layout) return 0.f;

    DWRITE_TEXT_METRICS tm = {};
    it->second.layout->GetMetrics(&tm);
    const int len = it->second.textLen;
    float base = tm.left;
    if (len == 0) return base;
    if (index <= 0) return base;

    DWRITE_HIT_TEST_METRICS hm = {};
    float px = 0.f, py = 0.f;
    if (index >= len) {
        it->second.layout->HitTestTextPosition((UINT32)(len - 1), TRUE, &px, &py, &hm);
        return base + px;
    }
    it->second.layout->HitTestTextPosition((UINT32)index, FALSE, &px, &py, &hm);
    return base + px;
}

int Renderer::TextIndexAt(uint32_t handle, float x) const {
    auto it = textEntries_.find(handle);
    if (it == textEntries_.end() || !it->second.layout) return 0;

    DWRITE_TEXT_METRICS tm = {};
    it->second.layout->GetMetrics(&tm);
    const int len = it->second.textLen;

    BOOL trailing = FALSE, inside = FALSE;
    DWRITE_HIT_TEST_METRICS hm = {};
    it->second.layout->HitTestPoint(x - tm.left, 1.f, &trailing, &inside, &hm);
    int idx = (int)hm.textPosition + (trailing ? 1 : 0);
    return idx < 0 ? 0 : (idx > len ? len : idx);
}

}
