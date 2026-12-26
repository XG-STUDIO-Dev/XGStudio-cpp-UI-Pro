// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Materials/Mica/Mica.h"

#include "xgui/Renderer.h"

#include "d3d/RenderCore.h"

#include <wincodec.h>

#include <cmath>
#include <string>
#include <vector>

namespace xgui {

namespace {

std::wstring DesktopWallpaperPath() {
    wchar_t buf[MAX_PATH] = {};
    if (SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, buf, 0) && buf[0])
        return buf;
    return std::wstring();
}

// 烘焙失败会安静地退化成纯色，所以输入源的情况必须留痕
void MicaLog(const wchar_t* fmt, ...) {
    wchar_t buf[512];
    va_list ap;
    va_start(ap, fmt);
    vswprintf_s(buf, fmt, ap);
    va_end(ap);
    FILE* f = _wfopen(L"xgui.log", L"a, ccs=UTF-8");
    if (f) { fwprintf(f, L"%s\n", buf); fclose(f); }
}

}

MaterialSpec MicaSpec(bool dark) {
    MaterialSpec s;
    s.kind = MaterialKind::Mica;
    s.tint = dark ? Color::Hex(0xFF202020) : Color::Hex(0xFFF3F3F3);
    s.tintOpacity = dark ? 0.68f : 0.72f;
    s.saturation = dark ? 0.40f : 0.30f;
    s.lumScale = dark ? 0.15f : 0.20f;
    s.lumOffset = dark ? 0.078f : 0.89f;
    s.bakeWidth = 640.f;
    s.blurSigma = s.bakeWidth / 24.f;
    s.noiseOpacity = 0.02f;
    s.fallback = dark ? Color::Hex(0xFF202020) : Color::Hex(0xFFF3F3F3);
    return s;
}

MaterialSpec MicaFallbackSpec(bool dark, const Color& desktopColor) {
    MaterialSpec s = MicaSpec(dark);
    s.tint = desktopColor;
    s.blurSigma = 0.f;  // 没有壁纸就没有可糊的东西
    return s;
}

bool Renderer::BakeMicaLike(const MaterialSpec& spec) {
    if (!core_ || !core_->Ready()) return false;

    const int bw = (int)Clampf(spec.bakeWidth, 64.f, 2048.f);
    const int bh = (bw * 9) / 16;

    std::vector<uint8_t> px((size_t)bw * bh * 4);
    {
        const uint32_t c = spec.fallback.Key();  // 0xAARRGGBB
        const uint8_t b = (uint8_t)(c & 0xFF), g = (uint8_t)((c >> 8) & 0xFF);
        const uint8_t r = (uint8_t)((c >> 16) & 0xFF), a = (uint8_t)((c >> 24) & 0xFF);
        for (size_t i = 0; i < (size_t)bw * bh; ++i) {
            px[i * 4 + 0] = b;
            px[i * 4 + 1] = g;
            px[i * 4 + 2] = r;
            px[i * 4 + 3] = a;
        }
    }

    bool haveSource = false;
    const std::wstring path = DesktopWallpaperPath();
    if (!path.empty() && wic_) {
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> dec;
        if (SUCCEEDED(wic_->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ,
                                                      WICDecodeMetadataCacheOnLoad, &dec)) && dec) {
            Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
            if (SUCCEEDED(dec->GetFrame(0, &frame)) && frame) {
                Microsoft::WRL::ComPtr<IWICBitmapScaler> scaler;
                if (SUCCEEDED(wic_->CreateBitmapScaler(&scaler)) && scaler &&
                    SUCCEEDED(scaler->Initialize(frame.Get(), (UINT)bw, (UINT)bh,
                                                 WICBitmapInterpolationModeFant))) {
                    Microsoft::WRL::ComPtr<IWICFormatConverter> conv;
                    if (SUCCEEDED(wic_->CreateFormatConverter(&conv)) && conv &&
                        SUCCEEDED(conv->Initialize(scaler.Get(), GUID_WICPixelFormat32bppPBGRA,
                                                   WICBitmapDitherTypeNone, nullptr, 0.f,
                                                   WICBitmapPaletteTypeMedianCut))) {
                        const UINT stride = (UINT)bw * 4;
                        if (SUCCEEDED(conv->CopyPixels(nullptr, stride, (UINT)px.size(),
                                                       px.data())))
                            haveSource = true;
                    }
                }
            }
        }
    }

    D3D11_TEXTURE2D_DESC td = {};
    td.Width = (UINT)bw;
    td.Height = (UINT)bh;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA init = {};
    init.pSysMem = px.data();
    init.SysMemPitch = (UINT)bw * 4;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> srcTex;
    if (FAILED(core_->Device()->CreateTexture2D(&td, &init, &srcTex)) || !srcTex) return false;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srcSRV;
    if (FAILED(core_->Device()->CreateShaderResourceView(srcTex.Get(), nullptr, &srcSRV)) ||
        !srcSRV)
        return false;

    const float sigma = haveSource ? (std::max)(0.f, spec.blurSigma) : 0.f;
    if (!core_->BakeMaterialPass(srcSRV.Get(), bw, bh, sigma, false)) return false;

    MicaLog(L"[mica] baked %dx%d sigma=%.1f source=%d", bw, bh, sigma, haveSource ? 1 : 0);
    return true;
}

}
