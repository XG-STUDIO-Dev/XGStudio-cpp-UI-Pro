// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0
//
// Linux/Qt5-6 renderer backend for XG Studio UI Pro.
// Keeps the public Renderer API and executes the same DrawList commands that
// the Windows Direct3D 11 backend consumed, via QPainter on a QImage.

#include "xgui/Renderer.h"
#include "xgui/Platform.h"

#include <QClipboard>
#include <QColor>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QStringList>
#include <QTextLayout>
#include <QTextLine>
#include <QTextLine>
#include <QTextOption>
#include <QTransform>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace xgui {

namespace {

bool gCtrlDown = false;
bool gShiftDown = false;

inline float Clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

QColor ToQColor(const Color& c) {
    return QColor::fromRgbF(Clamp01(c.r), Clamp01(c.g), Clamp01(c.b), Clamp01(c.a));
}

QString ToQString(const std::wstring& s) {
    return QString::fromStdWString(s);
}

QString ToKey(double v) {
    return QString::number(v, 'f', 2);
}

QImage BlurImage(const QImage& src, float sigmaPx) {
    if (src.isNull() || sigmaPx <= 0.1f) return src;
    // Downscale, box blur, upscale: fast approximation of a Gaussian blur that
    // is plenty for acrylic backgrounds and drop shadows.
    const float factor = std::max(1.f, sigmaPx / 2.5f);
    const int sw = std::max(1, int(std::round(src.width() / factor)));
    const int sh = std::max(1, int(std::round(src.height() / factor)));
    QImage img = src.scaled(sw, sh, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                     .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int radius = std::max(1, int(std::round(sigmaPx / factor * 0.7f)));
    const int w = img.width(), h = img.height();

    auto blurPass = [&](bool horizontal) {
        QImage out = img.copy();
        const int len = horizontal ? w : h;
        const int lines = horizontal ? h : w;
        std::vector<uint32_t> sums(len);
        for (int l = 0; l < lines; ++l) {
            auto at = [&](int i) -> QRgb {
                i = std::clamp(i, 0, len - 1);
                return horizontal ? reinterpret_cast<const QRgb*>(img.constScanLine(l))[i]
                                  : reinterpret_cast<const QRgb*>(img.constScanLine(i))[l];
            };
            uint32_t sa = 0, sr = 0, sg = 0, sb = 0;
            for (int i = -radius; i <= radius; ++i) {
                const QRgb p = at(i);
                sa += qAlpha(p); sr += qRed(p); sg += qGreen(p); sb += qBlue(p);
            }
            const uint32_t n = uint32_t(radius * 2 + 1);
            for (int i = 0; i < len; ++i) {
                QRgb* dst = horizontal ? reinterpret_cast<QRgb*>(out.scanLine(l))
                                       : reinterpret_cast<QRgb*>(out.scanLine(i));
                dst[horizontal ? i : l] = qRgba(sr / n, sg / n, sb / n, sa / n);
                const QRgb add = at(i + radius + 1);
                const QRgb sub = at(i - radius);
                sa += qAlpha(add) - qAlpha(sub);
                sr += qRed(add) - qRed(sub);
                sg += qGreen(add) - qGreen(sub);
                sb += qBlue(add) - qBlue(sub);
            }
        }
        img = out;
    };
    blurPass(true);
    blurPass(false);
    blurPass(true);
    blurPass(false);
    return img.scaled(src.width(), src.height(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

} // namespace

// Platform clipboard/modifier state used by the UI library.
bool CtrlDown() { return gCtrlDown; }
bool ShiftDown() { return gShiftDown; }
void SetModifierState(bool ctrl, bool shift) {
    gCtrlDown = ctrl;
    gShiftDown = shift;
}
std::wstring ClipboardText() {
    if (!QGuiApplication::clipboard()) return {};
    return QGuiApplication::clipboard()->text().toStdWString();
}
void SetClipboardText(const std::wstring& text) {
    if (!QGuiApplication::clipboard()) return;
    QGuiApplication::clipboard()->setText(ToQString(text));
}

struct Renderer::Impl {
    int pxW = 0, pxH = 0;
    float dpi = 96.f;
    bool ready = false;
    bool offscreen = true;
    bool verifyPresent = false;

    QImage image;
    QImage prev;

    struct ImageSlot {
        QImage img;
        float w = 0.f, h = 0.f;
        bool valid = false;
    };
    std::vector<ImageSlot> images;
    std::unordered_map<std::wstring, uint32_t> imageIds;

    std::vector<ShadowSpec> shadows;
    std::unordered_map<std::wstring, uint32_t> shadowIds;
    std::unordered_map<std::wstring, QImage> shadowCache;

    std::vector<MaterialSpec> materials;
    std::unordered_map<uint32_t, uint32_t> materialKeys;
    uint32_t backdrop = kNoMaterial;
    bool backdropActive = true;

    std::vector<std::wstring> privateFamilies;
    std::unordered_map<std::wstring, std::wstring> fontFileFamilies;
    std::wstring privateFamily;

    struct TextEntry {
        std::wstring key;
        QString display;
        std::unique_ptr<QTextLayout> layout;
        TextSpec spec;
        float maxWidth = 0.f;
        int textLen = 0;
        Rect bounds;
        uint64_t lastUsed = 0;
        std::list<uint32_t>::iterator lru;
    };
    std::unordered_map<uint32_t, TextEntry> texts;
    std::unordered_map<std::wstring, uint32_t> textIds;
    std::list<uint32_t> textLru;
    uint32_t nextTextId = 1;
    uint32_t textEpoch = 0;
    uint64_t textFrame = 0;
    std::unordered_map<std::wstring, QFont> fontCache;

    float Scale() const { return dpi > 0.f ? dpi / 96.f : 1.f; }
    Rect ClientRect() const {
        const float s = Scale();
        return Rect(0.f, 0.f, pxW / s, pxH / s);
    }

    QFont FontFor(const TextSpec& spec) {
        std::wstring key = spec.family;
        key.push_back(L'|');
        wchar_t buf[128];
        swprintf_s(buf, L"%.2f|%d|%.2f", spec.size, spec.weight, spec.letterSpacing);
        key += buf;
        auto it = fontCache.find(key);
        if (it != fontCache.end()) return it->second;

        const QString req = ToQString(spec.family);
        QStringList fams;
        fams << req;
        const QString lower = req.toLower();
        if (lower.contains("icon") || lower.contains("mdl2") || lower.contains("symbol")) {
            fams << QStringLiteral("Segoe Fluent Icons") << QStringLiteral("Segoe MDL2 Assets")
                 << QStringLiteral("Noto Sans Symbols 2") << QStringLiteral("Noto Sans Symbols")
                 << QStringLiteral("DejaVu Sans");
        } else if (lower.contains("consolas") || lower.contains("cascadia") || lower.contains("mono")) {
            fams << QStringLiteral("DejaVu Sans Mono") << QStringLiteral("Noto Sans Mono");
        } else if (lower.contains("segoe") || lower.contains("yahei") || lower.isEmpty()) {
            fams << QStringLiteral("Noto Sans CJK SC") << QStringLiteral("Noto Sans")
                 << QStringLiteral("DejaVu Sans");
        } else {
            fams << QStringLiteral("Noto Sans CJK SC") << QStringLiteral("Noto Sans")
                 << QStringLiteral("DejaVu Sans");
        }
        QFont f;
        f.setFamilies(fams);
        f.setPointSizeF(std::max(1.f, spec.size) * 0.75f);
        if (spec.weight >= 700) f.setWeight(QFont::Bold);
        else if (spec.weight >= 600) f.setWeight(QFont::DemiBold);
        else if (spec.weight >= 500) f.setWeight(QFont::Medium);
        else f.setWeight(QFont::Normal);
        if (spec.letterSpacing != 0.f)
            f.setLetterSpacing(QFont::AbsoluteSpacing, spec.letterSpacing);
        f.setStyleStrategy(QFont::PreferAntialias);
        fontCache.emplace(std::move(key), f);
        return f;
    }

    void EvictTextBatch(bool protectCurrentFrame) {
        size_t removed = 0;
        auto it = textLru.begin();
        while (it != textLru.end() && removed < 256) {
            auto cur = it++;
            auto eit = texts.find(*cur);
            if (eit == texts.end()) {
                textLru.erase(cur);
                continue;
            }
            if (protectCurrentFrame && eit->second.lastUsed == textFrame) continue;
            textIds.erase(eit->second.key);
            texts.erase(eit);
            textLru.erase(cur);
            ++removed;
        }
        if (removed) ++textEpoch;
    }

    void BuildShadowCacheMiss(const ShadowSpec& spec, float w, float h, float r,
                              const QImage** out) {
        (void)spec; (void)w; (void)h; (void)r; (void)out;
    }
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}
Renderer::~Renderer() = default;

bool Renderer::InitWindow(void*, bool) {
    return InitOffscreen(800, 600, 96.f);
}

bool Renderer::InitOffscreen(int pixelW, int pixelH, float dpi) {
    Impl& I = *impl_;
    I.pxW = pixelW > 0 ? pixelW : 1;
    I.pxH = pixelH > 0 ? pixelH : 1;
    I.dpi = dpi > 0.f ? dpi : 96.f;
    I.image = QImage(I.pxW, I.pxH, QImage::Format_ARGB32_Premultiplied);
    I.image.fill(Qt::transparent);
    I.prev = I.image;
    I.ready = true;
    return true;
}

bool Renderer::Ready() const { return impl_->ready; }

float Renderer::Dpi() const { return impl_->dpi; }
float Renderer::Scale() const { return impl_->Scale(); }

Size Renderer::PixelSize() const { return Size{ float(impl_->pxW), float(impl_->pxH) }; }

Rect Renderer::ClientRect() const { return impl_->ClientRect(); }

void Renderer::Resize(int pixelW, int pixelH, float dpi) {
    Impl& I = *impl_;
    pixelW = std::max(1, pixelW);
    pixelH = std::max(1, pixelH);
    if (dpi <= 0.f) dpi = 96.f;
    if (pixelW == I.pxW && pixelH == I.pxH && dpi == I.dpi) return;
    I.pxW = pixelW;
    I.pxH = pixelH;
    I.dpi = dpi;
    I.image = QImage(I.pxW, I.pxH, QImage::Format_ARGB32_Premultiplied);
    I.image.fill(Qt::transparent);
    I.prev = I.image;
}

void Renderer::InvalidateAll() {}

uint32_t Renderer::AddText(const std::wstring& text, const TextSpec& spec, float maxWidth) {
    Impl& I = *impl_;
    if (maxWidth <= 0.f) maxWidth = 1e6f;
    wchar_t buf[256];
    swprintf_s(buf, L"%s|%.2f|%d|%d|%.2f|%.2f|%d|%.2f|%d",
               spec.family.c_str(), spec.size, spec.weight, spec.wrap ? 1 : 0,
               spec.lineHeight, spec.letterSpacing, spec.align, maxWidth, spec.ellipsis ? 1 : 0);
    std::wstring key(buf);
    key.push_back(L'\x1F');
    key.append(text);

    auto hit = I.textIds.find(key);
    if (hit != I.textIds.end()) {
        auto eit = I.texts.find(hit->second);
        if (eit != I.texts.end()) {
            eit->second.lastUsed = I.textFrame;
            I.textLru.splice(I.textLru.end(), I.textLru, eit->second.lru);
            return hit->second;
        }
        I.textIds.erase(hit);
    }
    if (I.texts.size() >= 8192) I.EvictTextBatch(true);

    QFont font = I.FontFor(spec);
    QString qtext = ToQString(text);
    QString display = qtext;
    if (spec.ellipsis && !spec.wrap && maxWidth < 1e5f) {
        QFontMetricsF fm(font);
        display = fm.elidedText(qtext, Qt::ElideRight, maxWidth);
    }

    auto layout = std::make_unique<QTextLayout>(display, font);
    QTextOption opt;
    opt.setWrapMode(spec.wrap ? QTextOption::WrapAtWordBoundaryOrAnywhere : QTextOption::NoWrap);
    opt.setAlignment(Qt::AlignLeft);
    layout->setTextOption(opt);

    layout->beginLayout();
    float y = 0.f;
    float maxLineW = 0.f;
    int lines = 0;
    for (;;) {
        QTextLine line = layout->createLine();
        if (!line.isValid()) break;
        const float avail = spec.wrap ? maxWidth : 1e7f;
        line.setLineWidth(avail);
        const float lw = line.naturalTextWidth();
        float offX = 0.f;
        if (maxWidth < 1e5f && spec.align != 0) {
            offX = spec.align == 1 ? (maxWidth - lw) * 0.5f : (maxWidth - lw);
            if (offX < 0.f) offX = 0.f;
        }
        float lineAdvance = line.height();
        float vOff = 0.f;
        if (spec.lineHeight > 0.f) {
            lineAdvance = spec.lineHeight;
            vOff = (spec.lineHeight - line.height()) * 0.5f;
            if (vOff < 0.f) vOff = 0.f;
        }
        line.setPosition(QPointF(offX, y + vOff));
        y += lineAdvance;
        maxLineW = std::max(maxLineW, lw);
        ++lines;
        if (!spec.wrap) break;
    }
    layout->endLayout();

    // Single-line layout width should exclude trailing whitespace and the
    // alignment offset, matching the DirectWrite backend's TextBounds().
    float boundsW = maxLineW;
    float boundsH = y;
    if (lines > 0) {
        const QTextLine first = layout->lineAt(0);
        if (first.isValid()) {
            if (text.empty()) boundsW = 0.f;
            else if (lines == 1) {
                const int n = int(display.size());
                const qreal endX = n > 0 ? first.cursorToX(n - 1, QTextLine::Trailing) : 0.0;
                boundsW = std::max(0.f, float(endX - first.x()));
            }
        }
    }

    Impl::TextEntry entry;
    entry.key = key;
    entry.display = display;
    entry.layout = std::move(layout);
    entry.spec = spec;
    entry.maxWidth = maxWidth;
    entry.textLen = int(display.size());
    entry.bounds = Rect(0.f, 0.f, boundsW, boundsH);
    entry.lastUsed = I.textFrame;
    uint32_t id = I.nextTextId++;
    if (id == 0 || id == 0xFFFFFFFFu) id = I.nextTextId++;
    I.textIds[key] = id;
    I.textLru.push_back(id);
    entry.lru = std::prev(I.textLru.end());
    I.texts.emplace(id, std::move(entry));
    return id;
}

bool Renderer::HasFontFamily(const wchar_t* family) const {
    if (!family) return false;
    const QString fam = ToQString(family);
    return QFontDatabase::families().contains(fam);
}

bool Renderer::LoadFontFile(const std::wstring& path) {
    Impl& I = *impl_;
    const int id = QFontDatabase::addApplicationFont(ToQString(path));
    if (id < 0) return false;
    const QStringList fams = QFontDatabase::applicationFontFamilies(id);
    if (fams.isEmpty()) return false;
    const std::wstring family = fams.first().toStdWString();
    I.fontFileFamilies[path] = family;
    if (std::find(I.privateFamilies.begin(), I.privateFamilies.end(), family) == I.privateFamilies.end())
        I.privateFamilies.push_back(family);
    I.privateFamily = family;
    I.fontCache.clear();
    return true;
}

const std::wstring& Renderer::LoadedFontFamily() const { return impl_->privateFamily; }

const std::wstring& Renderer::FamilyOfFile(const std::wstring& path) const {
    static const std::wstring kEmpty;
    auto it = impl_->fontFileFamilies.find(path);
    return it == impl_->fontFileFamilies.end() ? kEmpty : it->second;
}

bool Renderer::IsPrivateFamily(const std::wstring& family) const {
    const auto& v = impl_->privateFamilies;
    return std::find(v.begin(), v.end(), family) != v.end();
}

uint32_t Renderer::AddShadow(const ShadowSpec& spec) {
    Impl& I = *impl_;
    std::wstring key;
    wchar_t buf[256];
    for (int i = 0; i < spec.count; ++i) {
        swprintf_s(buf, L"%.2f,%.2f,%.2f,%08X;",
                   spec.layers[i].sigma, spec.layers[i].dx, spec.layers[i].dy,
                   spec.layers[i].color.Key());
        key += buf;
    }
    auto it = I.shadowIds.find(key);
    if (it != I.shadowIds.end()) return it->second;
    uint32_t id = uint32_t(I.shadows.size());
    I.shadows.push_back(spec);
    I.shadowIds[key] = id;
    return id;
}

float Renderer::ShadowPad(uint32_t specId) const {
    const auto& shadows = impl_->shadows;
    if (specId >= shadows.size()) return 0.f;
    const ShadowSpec& spec = shadows[specId];
    float maxSigma = 0.f, maxOff = 0.f;
    for (int i = 0; i < spec.count; ++i) {
        maxSigma = std::max(maxSigma, spec.layers[i].sigma);
        maxOff = std::max(maxOff, std::max(std::abs(spec.layers[i].dx),
                                           std::abs(spec.layers[i].dy)));
    }
    return maxSigma * 3.f + maxOff + 2.f;
}

uint32_t Renderer::AddMaterial(const MaterialSpec& spec) {
    Impl& I = *impl_;
    const uint32_t key = MaterialKeyHash(spec);
    auto it = I.materialKeys.find(key);
    if (it != I.materialKeys.end()) return it->second;
    uint32_t id = uint32_t(I.materials.size());
    I.materials.push_back(spec);
    I.materialKeys[key] = id;
    return id;
}

const MaterialSpec* Renderer::MaterialOf(uint32_t id) const {
    if (id >= impl_->materials.size()) return nullptr;
    return &impl_->materials[id];
}

void Renderer::SetBackdrop(uint32_t material) {
    if (impl_->backdrop == material) return;
    impl_->backdrop = material;
    InvalidateAll();
}

uint32_t Renderer::Backdrop() const { return impl_->backdrop; }

void Renderer::SetBackdropActive(bool active) { impl_->backdropActive = active; }
bool Renderer::BackdropActive() const { return impl_->backdropActive; }
void Renderer::InvalidateMaterials() {}

uint32_t Renderer::AddImagePixels(const void* bgra, int w, int h, int stride) {
    Impl& I = *impl_;
    if (!bgra || w <= 0 || h <= 0) return 0xFFFFFFFFu;
    if (stride <= 0) stride = w * 4;
    QImage img(w, h, QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < h; ++y)
        std::memcpy(img.scanLine(y), static_cast<const uint8_t*>(bgra) + size_t(y) * stride, size_t(w) * 4);
    Impl::ImageSlot slot;
    slot.img = img;
    slot.w = float(w);
    slot.h = float(h);
    slot.valid = true;
    I.images.push_back(slot);
    return uint32_t(I.images.size() - 1);
}

uint32_t Renderer::AddImageFile(const std::wstring& path) {
    Impl& I = *impl_;
    auto it = I.imageIds.find(path);
    if (it != I.imageIds.end()) return it->second;
    if (path.empty()) return 0xFFFFFFFFu;
    QImage img(ToQString(path));
    if (img.isNull()) return 0xFFFFFFFFu;
    img = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    Impl::ImageSlot slot;
    slot.img = img;
    slot.w = float(img.width());
    slot.h = float(img.height());
    slot.valid = true;
    uint32_t handle = uint32_t(I.images.size());
    I.images.push_back(slot);
    I.imageIds[path] = handle;
    return handle;
}

bool Renderer::ImageSize(uint32_t handle, float* w, float* h) const {
    const auto& images = impl_->images;
    if (handle >= images.size() || !images[handle].valid) return false;
    if (w) *w = images[handle].w;
    if (h) *h = images[handle].h;
    return true;
}

Rect Renderer::TextBounds(uint32_t handle) const {
    auto it = impl_->texts.find(handle);
    return it == impl_->texts.end() ? Rect() : it->second.bounds;
}

uint32_t Renderer::TextEpoch() const { return impl_->textEpoch; }

float Renderer::TextCaretX(uint32_t handle, int index) const {
    const Impl& I = *impl_;
    auto it = I.texts.find(handle);
    if (it == I.texts.end() || !it->second.layout) return 0.f;
    const Impl::TextEntry& e = it->second;
    const QTextLayout& layout = *e.layout;
    const int len = int(e.display.size());
    if (len == 0) return 0.f;
    index = std::clamp(index, 0, len);
    QTextLine line = layout.lineForTextPosition(std::min(index, len - 1));
    if (!line.isValid()) line = layout.lineAt(layout.lineCount() - 1);
    if (!line.isValid()) return 0.f;
    return float(line.cursorToX(index));
}

int Renderer::TextIndexAt(uint32_t handle, float x) const {
    const Impl& I = *impl_;
    auto it = I.texts.find(handle);
    if (it == I.texts.end() || !it->second.layout) return 0;
    const Impl::TextEntry& e = it->second;
    const QTextLayout& layout = *e.layout;
    const int len = int(e.display.size());
    if (len == 0) return 0;
    QTextLine line = layout.lineForTextPosition(std::clamp(0, 0, len - 1));
    if (!line.isValid()) line = layout.lineAt(0);
    if (!line.isValid()) return 0;
    const int idx = line.xToCursor(x - float(line.x()));
    return std::clamp(idx, 0, len);
}

namespace {

struct PaintState {
    QPainter* p = nullptr;
    const Renderer::Impl* impl = nullptr;
    QImage* prev = nullptr;
    float scale = 1.f;
    Renderer::Stats* stats = nullptr;
    const std::vector<ShadowSpec>* shadows = nullptr;
    std::unordered_map<std::wstring, QImage>* shadowCache = nullptr;
    const std::vector<MaterialSpec>* materials = nullptr;
};

QImage MakeShadow(const ShadowLayer& L, float w, float h, float r) {
    const float pad = std::max(0.5f, L.sigma * 2.f);
    const int iw = std::max(1, int(std::ceil(w + pad * 2.f)));
    const int ih = std::max(1, int(std::ceil(h + pad * 2.f)));
    QImage img(iw, ih, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    {
        QPainter p(&img);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        p.setBrush(ToQColor(L.color));
        const float rad = std::max(0.f, std::min(r, std::min(w, h) * 0.5f));
        p.drawRoundedRect(QRectF(pad, pad, w, h), rad, rad);
    }
    return BlurImage(img, L.sigma);
}

void PaintBackdropBase(const PaintState& st, const Rect& clip) {
    const auto& I = *st.impl;
    if (I.backdrop >= I.materials.size()) return;
    const MaterialSpec& s = I.materials[I.backdrop];
    QPainter& p = *st.p;
    const Rect client = I.ClientRect();
    if (s.kind == MaterialKind::Solid) {
        p.fillRect(QRectF(client.x, client.y, client.w, client.h), ToQColor(s.fallback));
        return;
    }
    // Mica/MicaAlt/Acrylic window base. No wallpaper source on the offscreen
    // path, so composite fallback + tint (close to the Windows fallback).
    QColor base = ToQColor(s.fallback);
    if (s.tintOpacity > 0.f) {
        const QColor tint = ToQColor(s.tint);
        const float t = Clamp01(s.tintOpacity);
        base = QColor::fromRgbF(base.redF() * (1 - t) + tint.redF() * t,
                                base.greenF() * (1 - t) + tint.greenF() * t,
                                base.blueF() * (1 - t) + tint.blueF() * t, 1.f);
    }
    if (!I.backdropActive) {
        const float lum = 0.3f * base.redF() + 0.59f * base.greenF() + 0.11f * base.blueF();
        base = QColor::fromRgbF(lum, lum, lum, 1.f);
    }
    p.fillRect(QRectF(clip.x, clip.y, clip.w, clip.h), base);
}

void PaintAcrylic(const PaintState& st, const Rect& dest, float radius, uint32_t material,
                  float opacity) {
    QPainter& p = *st.p;
    const auto& materials = *st.materials;
    const MaterialSpec* spec = material < materials.size() ? &materials[material] : nullptr;
    QPainterPath path;
    const float rad = std::max(0.f, std::min(radius, std::min(dest.w, dest.h) * 0.5f));
    path.addRoundedRect(QRectF(dest.x, dest.y, dest.w, dest.h), rad, rad);
    p.save();
    p.setClipPath(path, Qt::IntersectClip);
    p.setOpacity(p.opacity() * Clamp01(opacity));
    if (spec && st.prev && !st.prev->isNull() && spec->kind != MaterialKind::Solid) {
        const float sc = st.scale;
        const QRect srcDev(int(std::floor(dest.x * sc)), int(std::floor(dest.y * sc)),
                           std::max(1, int(std::ceil(dest.w * sc))),
                           std::max(1, int(std::ceil(dest.h * sc))));
        const QRect clipped = srcDev.intersected(st.prev->rect());
        QImage blurred;
        if (!clipped.isEmpty()) {
            const float sigma = spec->kind == MaterialKind::Acrylic ? spec->blurSigma * sc : 6.f;
            blurred = BlurImage(st.prev->copy(clipped), sigma);
        }
        if (!blurred.isNull()) {
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            p.drawImage(QRectF(clipped.x() / sc, clipped.y() / sc, clipped.width() / sc,
                               clipped.height() / sc), blurred);
        }
        if (spec->tintOpacity > 0.f) {
            const QColor tint = ToQColor(spec->tint);
            QColor t = tint;
            t.setAlphaF(Clamp01(spec->tintOpacity));
            p.fillRect(QRectF(dest.x, dest.y, dest.w, dest.h), t);
        }
    } else {
        const Color fb = spec ? spec->fallback : Color::Hex(0xFFF3F3F3);
        p.fillPath(path, ToQColor(fb));
    }
    p.restore();
}

void PaintCommands(const PaintState& st, const DrawList& list, const Rect& clip) {
    QPainter& p = *st.p;
    QImage* prev = st.prev;
    const auto& shadows = *st.shadows;
    auto& shadowCache = *st.shadowCache;
    (void)prev;

    // Track base transform from the painter (scale). Save/restore around pushes.
    QTransform baseTransform = p.transform();

    auto makeShadowFor = [&](const ShadowLayer& L, float w, float h, float r) -> const QImage* {
        wchar_t keybuf[160];
        swprintf_s(keybuf, L"%d,%d,%d,%.2f:%08X", int(std::lround(w)), int(std::lround(h)),
                   int(std::lround(r)), double(L.sigma), L.color.Key());
        std::wstring key(keybuf);
        auto it = shadowCache.find(key);
        if (it != shadowCache.end()) return &it->second;
        if (shadowCache.size() > 256) shadowCache.clear();
        QImage img = MakeShadow(L, w, h, r);
        auto [ins, ok] = shadowCache.emplace(std::move(key), std::move(img));
        return &ins->second;
    };

    for (const Cmd& k : list.cmds) {
        switch (k.op) {
        case Op::PushTranslate:
            p.save();
            p.translate(k.f[0], k.f[1]);
            break;
        case Op::PushTransform: {
            p.save();
            const float px = k.f[2], py = k.f[3];
            p.translate(px, py);
            p.scale(k.f[0], k.f[1]);
            p.translate(-px, -py);
            break;
        }
        case Op::PushRotate: {
            p.save();
            const float px = k.f[1], py = k.f[2];
            p.translate(px, py);
            p.rotate(k.f[0]);
            p.translate(-px, -py);
            break;
        }
        case Op::PopTransform:
            p.restore();
            break;
        case Op::PushClip: {
            p.save();
            p.setClipRect(QRectF(k.f[0], k.f[1], k.f[2], k.f[3]), Qt::IntersectClip);
            break;
        }
        case Op::PushClipRound: {
            p.save();
            QPainterPath path;
            const float rr = std::min(k.f[4], std::min(k.f[2], k.f[3]) * 0.5f);
            path.addRoundedRect(QRectF(k.f[0], k.f[1], k.f[2], k.f[3]), std::max(0.f, rr), std::max(0.f, rr));
            p.setClipPath(path, Qt::IntersectClip);
            break;
        }
        case Op::PopClip:
            p.restore();
            break;
        case Op::PushLayer:
            p.save();
            p.setOpacity(p.opacity() * Clamp01(k.f[0]));
            break;
        case Op::PopLayer:
            p.restore();
            break;
        case Op::FillRect: {
            QColor c = ToQColor(k.color);
            if (c.alphaF() <= 0.f) break;
            float x0 = k.f[0], y0 = k.f[1], w = k.f[2], h = k.f[3];
            p.fillRect(QRectF(x0, y0, w, h), c);
            st.stats->drawCalls++;
            break;
        }
        case Op::FillRound: {
            if (k.f[2] <= 0.f || k.f[3] <= 0.f) break;
            const float rad = std::max(0.f, std::min(k.f[4], std::min(k.f[2], k.f[3]) * 0.5f));
            p.setPen(Qt::NoPen);
            p.setBrush(ToQColor(k.color));
            p.drawRoundedRect(QRectF(k.f[0], k.f[1], k.f[2], k.f[3]), rad, rad);
            st.stats->drawCalls++;
            break;
        }
        case Op::StrokeRound: {
            if (k.f[2] <= 0.f || k.f[3] <= 0.f) break;
            const float sw = k.f[5] > 0.f ? k.f[5] : 1.f;
            const float rad = std::max(0.f, std::min(k.f[4], std::min(k.f[2], k.f[3]) * 0.5f));
            QPen pen(ToQColor(k.color), sw);
            pen.setJoinStyle(Qt::RoundJoin);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            const float half = sw * 0.5f;
            p.drawRoundedRect(QRectF(k.f[0] + half, k.f[1] + half, k.f[2] - sw, k.f[3] - sw),
                              std::max(0.f, rad - half), std::max(0.f, rad - half));
            st.stats->drawCalls++;
            break;
        }
        case Op::Shadow: {
            if (k.a >= shadows.size()) break;
            const ShadowSpec& spec = shadows[k.a];
            for (int n = 0; n < spec.count; ++n) {
                const ShadowLayer& L = spec.layers[n];
                if (L.color.a <= 0.f) continue;
                const float pad = std::max(0.5f, L.sigma * 2.f);
                const QImage* img = makeShadowFor(L, k.f[2], k.f[3], k.f[4]);
                if (!img || img->isNull()) continue;
                p.setRenderHint(QPainter::SmoothPixmapTransform, true);
                const float sx = (k.f[2] + pad * 2.f) / std::max(1, img->width());
                const float sy = (k.f[3] + pad * 2.f) / std::max(1, img->height());
                p.drawImage(QRectF(k.f[0] + L.dx - pad, k.f[1] + L.dy - pad,
                                   img->width() * sx, img->height() * sy), *img);
                st.stats->drawCalls++;
            }
            break;
        }
        case Op::Text: {
            auto it = st.impl->texts.find(k.a);
            if (it == st.impl->texts.end() || !it->second.layout) break;
            p.save();
            QPen pen(ToQColor(k.color));
            p.setPen(pen);
            it->second.layout->draw(&p, QPointF(k.f[0], k.f[1]));
            p.restore();
            st.stats->drawCalls++;
            break;
        }
        case Op::Line: {
            const float sw = k.f[4] > 0.f ? k.f[4] : 1.f;
            QPen pen(ToQColor(k.color), sw, Qt::SolidLine, Qt::RoundCap);
            p.setPen(pen);
            p.drawLine(QPointF(k.f[0], k.f[1]), QPointF(k.f[2], k.f[3]));
            st.stats->drawCalls++;
            break;
        }
        case Op::Underline: {
            const float w = k.f[5] > 0.f ? k.f[5] : 1.f;
            const float rad = k.f[4];
            const float inset = std::min(rad * 0.5f, 1.f);
            const float x = k.f[0] + inset;
            const float width = k.f[2] - inset * 2.f;
            if (width < 1.f || w <= 0.f) break;
            const float r = std::min(inset, w * 0.5f);
            p.setPen(Qt::NoPen);
            p.setBrush(ToQColor(k.color));
            p.drawRoundedRect(QRectF(x, k.f[1] + k.f[3] - w, width, w), r, r);
            st.stats->drawCalls++;
            break;
        }
        case Op::Circle: {
            if (k.f[2] <= 0.f) break;
            p.setPen(Qt::NoPen);
            p.setBrush(ToQColor(k.color));
            p.drawEllipse(QPointF(k.f[0], k.f[1]), k.f[2], k.f[2]);
            st.stats->drawCalls++;
            break;
        }
        case Op::Arc: {
            if (k.f[2] <= 0.f || k.f[5] <= 0.f) break;
            const float w = k.f[5];
            QPen pen(ToQColor(k.color), w, Qt::SolidLine, Qt::RoundCap);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            const float rad = std::max(1.f, k.f[2] - w * 0.5f);
            const QRectF r(k.f[0] - rad, k.f[1] - rad, rad * 2.f, rad * 2.f);
            p.drawArc(r, int(std::round(-k.f[3] * 16.f)), int(std::round(-k.f[4] * 16.f)));
            st.stats->drawCalls++;
            break;
        }
        case Op::Bitmap: {
            const uint32_t handle = k.a;
            if (handle >= st.impl->images.size() || !st.impl->images[handle].valid) break;
            const Rect dest(k.f[0], k.f[1], k.f[2], k.f[3]);
            if (dest.Empty()) break;
            const float rad = k.f[4];
            p.save();
            if (rad > 0.f) {
                QPainterPath path;
                const float rr = std::min(rad, std::min(dest.w, dest.h) * 0.5f);
                path.addRoundedRect(QRectF(dest.x, dest.y, dest.w, dest.h), rr, rr);
                p.setClipPath(path, Qt::IntersectClip);
            }
            p.setRenderHint(QPainter::SmoothPixmapTransform, true);
            p.drawImage(QRectF(dest.x, dest.y, dest.w, dest.h), st.impl->images[handle].img);
            p.restore();
            st.stats->drawCalls++;
            break;
        }
        case Op::Backdrop: {
            const Rect dest(k.f[0], k.f[1], k.f[2], k.f[3]);
            if (dest.Empty()) break;
            const float op = k.f[5] <= 0.f ? 1.f : Clamp01(k.f[5]);
            PaintAcrylic(st, dest, k.f[4], k.a, op);
            st.stats->drawCalls++;
            break;
        }
        default:
            break;
        }
    }
    p.setTransform(baseTransform);
}

} // namespace

void Renderer::Draw(const DrawList& list, const Rect& dirty) {
    Impl& I = *impl_;
    if (!I.ready) return;
    const auto t0 = std::chrono::steady_clock::now();
    const Rect clip = dirty.Intersect(I.ClientRect());
    if (clip.Empty()) return;

    I.prev = I.image.copy();

    QPainter p(&I.image);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    const float sc = I.Scale();
    p.scale(sc, sc);
    p.setClipRect(QRectF(clip.x, clip.y, clip.w, clip.h));

    PaintState st;
    st.p = &p;
    st.impl = &I;
    st.prev = &I.prev;
    st.scale = sc;
    st.stats = &stats_;
    st.shadows = &I.shadows;
    st.shadowCache = &I.shadowCache;
    st.materials = &I.materials;

    const auto tb0 = std::chrono::steady_clock::now();
    PaintBackdropBase(st, clip);
    const auto tb1 = std::chrono::steady_clock::now();
    stats_.backdropMs = std::chrono::duration<double, std::milli>(tb1 - tb0).count();

    const auto tc0 = std::chrono::steady_clock::now();
    PaintCommands(st, list, clip);
    const auto tc1 = std::chrono::steady_clock::now();
    stats_.cmdsMs = std::chrono::duration<double, std::milli>(tc1 - tc0).count();
    p.end();

    ++I.textFrame;
    ++stats_.frames;
    stats_.lastCpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    stats_.lastHr = 0;
}

void Renderer::Present() {}

bool Renderer::SavePng(const wchar_t* path) {
    if (!impl_->ready || !path) return false;
    return impl_->image.save(ToQString(path), "PNG");
}

bool Renderer::ReadPixels(std::vector<uint8_t>* bgra, int* outW, int* outH) const {
    const Impl& I = *impl_;
    if (!I.ready || !bgra) return false;
    const int w = I.image.width(), h = I.image.height();
    bgra->resize(size_t(w) * h * 4);
    for (int y = 0; y < h; ++y)
        std::memcpy(bgra->data() + size_t(y) * w * 4, I.image.constScanLine(y), size_t(w) * 4);
    if (outW) *outW = w;
    if (outH) *outH = h;
    return true;
}

bool Renderer::ReadBackBuffer(uint32_t, std::vector<uint8_t>* bgra) const {
    return ReadPixels(bgra, nullptr, nullptr);
}

uint32_t Renderer::BackBufferCount() const { return 1; }
void Renderer::SetVerifyPresent(bool on) { impl_->verifyPresent = on; }
void Renderer::ResetFrameStats() {
    stats_.drawCalls = 0;
    stats_.cmdsSkipped = 0;
    stats_.bakedShadows = 0;
}
const QImage& Renderer::Image() const { return impl_->image; }

} // namespace xgui
