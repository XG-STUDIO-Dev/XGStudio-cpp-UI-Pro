// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Renderer.h"

#include <cmath>

namespace xgui {

uint32_t Renderer::AddShadow(const ShadowSpec& spec) {
    wchar_t buf[256];
    std::wstring key;
    for (int i = 0; i < spec.count; ++i) {
        swprintf_s(buf, L"%.2f,%.2f,%.2f,%08X;",
                   spec.layers[i].sigma, spec.layers[i].dx, spec.layers[i].dy,
                   spec.layers[i].color.Key());
        key += buf;
    }
    auto it = shadowIds_.find(key);
    if (it != shadowIds_.end()) return it->second;

    uint32_t id = (uint32_t)shadowSpecs_.size();
    shadowSpecs_.push_back(spec);
    shadowIds_[key] = id;
    return id;
}

float Renderer::ShadowPad(uint32_t specId) const {
    if (specId >= shadowSpecs_.size()) return 0.f;
    const ShadowSpec& spec = shadowSpecs_[specId];
    float maxSigma = 0.f, maxOff = 0.f;
    for (int i = 0; i < spec.count; ++i) {
        maxSigma = (std::max)(maxSigma, spec.layers[i].sigma);
        maxOff = (std::max)(maxOff, (std::max)(std::abs(spec.layers[i].dx),
                                               std::abs(spec.layers[i].dy)));
    }
    return maxSigma * 3.f + maxOff + 2.f;
}

}
