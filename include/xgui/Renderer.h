// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "xgui/Export.h"
#include "xgui/Types.h"
#include "xgui/DrawList.h"
#include "xgui/Materials/Material.h"
#include "xgui/ShadowTypes.h"

#ifdef _WIN32
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct IDXGISwapChain1;
#else
#include <QImage>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#endif

namespace xgui {

#ifdef _WIN32
struct RenderCore;
struct Inst;
#endif

struct TextSpec {
    std::wstring family = L"Microsoft YaHei UI";
    float size = 14.f;
    int weight = 400;  // 400 regular / 600 semibold
    bool wrap = false;
    bool ellipsis = false;
    float lineHeight = 0.f;  // DIP，0 表示用字体默认
    float letterSpacing = 0.f;  // DIP
    int align = 0;
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

#ifdef _WIN32
    bool InitWindow(HWND hwnd, bool useComp = true);
#else
    bool InitWindow(void* native = nullptr, bool useComp = true);
#endif
    bool InitOffscreen(int pixelW, int pixelH, float dpi = 96.f);

    void Resize(int pixelW, int pixelH, float dpi);
    bool Ready() const;

#ifdef _WIN32
    float Dpi() const { return dpi_; }
    float Scale() const { return dpi_ / 96.f; }  // DIP → 物理像素
    Size PixelSize() const { return Size{ (float)pxW_, (float)pxH_ }; }
    Rect ClientRect() const { return Rect(0.f, 0.f, pxW_ / Scale(), pxH_ / Scale()); }
#else
    float Dpi() const;
    float Scale() const;
    Size PixelSize() const;
    Rect ClientRect() const;
#endif

    uint32_t AddText(const std::wstring& text, const TextSpec& spec, float maxWidth = 1e6f);
    bool HasFontFamily(const wchar_t* family) const;
    bool LoadFontFile(const std::wstring& path);
#ifdef _WIN32
    const std::wstring& LoadedFontFamily() const { return privateFamily_; }
#else
    const std::wstring& LoadedFontFamily() const;
#endif
    const std::wstring& FamilyOfFile(const std::wstring& path) const;
    bool IsPrivateFamily(const std::wstring& family) const;
    uint32_t AddShadow(const ShadowSpec& spec);

    static constexpr uint32_t kNoMaterial = 0xFFFFFFFFu;
    uint32_t AddMaterial(const MaterialSpec& spec);
    const MaterialSpec* MaterialOf(uint32_t id) const;

    void SetBackdrop(uint32_t material);
#ifdef _WIN32
    uint32_t Backdrop() const { return backdrop_; }
#else
    uint32_t Backdrop() const;
#endif
    void SetBackdropActive(bool active);
#ifdef _WIN32
    bool BackdropActive() const { return backdropActive_; }
#else
    bool BackdropActive() const;
#endif
    void InvalidateMaterials();

    uint32_t AddImageFile(const std::wstring& path);
    uint32_t AddImagePixels(const void* bgra, int w, int h, int stride = 0);
    bool ImageSize(uint32_t handle, float* w, float* h) const;
    // 该阴影规格需要外扩多少才能画全（3σ + 偏移 + 余量）。脏区必须用上它。
    float ShadowPad(uint32_t spec) const;
    Rect TextBounds(uint32_t handle) const;
#ifdef _WIN32
    // 文本句柄的"代"。文本缓存分批淘汰时自增，被淘汰的旧句柄不再有效；
    // 缓存过句柄的控件必须比对这个数，变了就把自己的句柄全丢掉重建。
    // 淘汰只在帧末发生（或超过硬上限时），同帧已加入 DrawList 的句柄不会被回收。
    uint32_t TextEpoch() const { return textEpoch_; }
#else
    uint32_t TextEpoch() const;
#endif
    // 文本布局里第 index 个字符左侧的 x（相对布局原点，DIP）。index 落在末尾时给最后一个字符的右侧。
    // 输入框的 caret、选区、鼠标定位都靠这两个，不用自己猜字宽。
    float TextCaretX(uint32_t handle, int index) const;
    int TextIndexAt(uint32_t handle, float x) const;

    void Draw(const DrawList& list, const Rect& dirty);
    void Present();
    void InvalidateAll();

    bool SavePng(const wchar_t* path);
#ifdef _WIN32
    bool ReadPixels(std::vector<uint8_t>* bgra, int* outW, int* outH);
    bool ReadBackBuffer(uint32_t index, std::vector<uint8_t>* bgra);
    UINT BackBufferCount() const;
    void SetVerifyPresent(bool on) { verifyPresent_ = on; }
#else
    bool ReadPixels(std::vector<uint8_t>* bgra, int* outW, int* outH) const;
    bool ReadBackBuffer(uint32_t index, std::vector<uint8_t>* bgra) const;
    uint32_t BackBufferCount() const;
    void SetVerifyPresent(bool on);
#endif

    struct Stats {
        uint32_t drawCalls = 0;  // 提交的绘制命令数
        uint32_t bakedShadows = 0;  // 保留字段（阴影不再烘位图，恒为 0）
        uint32_t dirtyRects = 0;
        double lastCpuMs = 0.0;
        double backdropMs = 0.0;  // 其中材质底那一段
        double cmdsMs = 0.0;  // 其中命令翻译那一段
        double preMs = 0.0;  // 其中材质准备那一段
        double endDrawMs = 0.0;  // 其中提交 GPU 那一段
        uint32_t cmdsSkipped = 0;  // 被脏区剔除、没进批次的命令数
        long lastHr = 0;
        uint64_t frames = 0;
    };
    const Stats& GetStats() const { return stats_; }
    void ResetFrameStats();

#ifndef _WIN32
    // Linux host integration: the renderer draws into this image.
    const QImage& Image() const;
    struct Impl;
#endif

private:
#ifdef _WIN32
    IDWriteTextLayout* LayoutOf(uint32_t handle) const;
    IDWriteTextFormat* Format(const TextSpec& spec);
    void EvictTextBatch(bool protectCurrentFrame);
    void TrimTextCache();
    bool CreateDevices();
    bool RecreateSize(int pixelW, int pixelH, float dpi);
    void ExecuteCmds(const DrawList& list, const Rect& clip);
    void PrepareFrameMaterials(const DrawList& list);
    bool BakeMicaLike(const MaterialSpec& spec);
    bool BakeAcrylic(const MaterialSpec& spec, const Rect& area);
    void DrawBackdrop(const Rect& clip);
    void VerifyBackBuffer(UINT index);
    bool ResolveImage(uint32_t handle, Rect* atlasPx, float* w, float* h) const;

    HWND hwnd_ = nullptr;
    bool comp_ = false;
    bool offscreen_ = false;
    int pxW_ = 0, pxH_ = 0;
    float dpi_ = 96.f;

    std::unique_ptr<RenderCore> core_;
    Microsoft::WRL::ComPtr<IDWriteFactory> dwrite_;
    Microsoft::WRL::ComPtr<IWICImagingFactory> wic_;

    struct PrivateFont {
        std::wstring family;
        Microsoft::WRL::ComPtr<IDWriteFontCollection> coll;
    };
    std::vector<PrivateFont> privateFonts_;
    std::unordered_map<std::wstring, std::wstring> fontFileFamilies_;  // 源路径 → 族名
    Microsoft::WRL::ComPtr<IDWriteFontCollection> systemColl_;  // 懒加载，查基线用
    std::wstring privateFamily_;  // 最近一次加载的族名（兼容旧调用点）

    std::unordered_map<std::wstring, Microsoft::WRL::ComPtr<IDWriteTextFormat>> formats_;
    struct TextEntry {
        std::wstring key;
        Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
        int textLen = 0;
        uint64_t lastUsed = 0;
        std::list<uint32_t>::iterator lru;
    };
    std::unordered_map<uint32_t, TextEntry> textEntries_;
    std::unordered_map<std::wstring, uint32_t> textIds_;
    std::list<uint32_t> textLru_;  // 旧 → 新
    uint32_t nextTextId_ = 1;
    uint32_t textEpoch_ = 0;
    uint64_t textFrame_ = 0;
    uint64_t textEvictFrame_ = ~0ull;

    std::vector<ShadowSpec> shadowSpecs_;
    std::unordered_map<std::wstring, uint32_t> shadowIds_;

    struct MaterialSlot {
        MaterialSpec spec;
        bool dirty = true;
        Rect region;
        bool baked = false;
    };
    std::vector<MaterialSlot> materials_;
    std::unordered_map<uint32_t, uint32_t> materialKeys_;
    uint32_t backdrop_ = 0xFFFFFFFFu;
    bool backdropActive_ = true;
    bool micaBaked_ = false;
    Rect acrylicRegion_;  // 本帧 Acrylic 快照的 DIP 区域

    std::unordered_map<std::wstring, uint32_t> imageIds_;
    struct ImageSlot {
        Rect atlasPx;  // 图集里的像素矩形
        float w = 0.f, h = 0.f;  // 原始尺寸（DIP）
        bool valid = false;
    };
    std::vector<ImageSlot> images_;

    uint64_t clock_ = 0;
    std::vector<Rect> pending_;
    bool fullDirty_ = true;
    bool verifyPresent_ = false;

    Stats stats_;
#else
    std::unique_ptr<Impl> impl_;
    Stats stats_;
#endif
};

}
