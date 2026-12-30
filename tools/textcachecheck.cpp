// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Renderer.h"
#include "xgui/Theme.h"
#include "xgui/packs/Fluent2.h"

#include "xgui/components/Input.h"
#include "xgui/components/ScrollView.h"
#include "xgui/components/VirtualList.h"

#include <cmath>
#include <cstdio>
#include <string>

using namespace xgui;

int wmain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Renderer renderer;
    if (!renderer.InitOffscreen(640, 480, 96.f)) {
        printf("renderer init failed\n");
        return 1;
    }

    Theme theme;
    ApplyFluent2(theme);

    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        printf("%s %s\n", ok ? "PASS" : "FAIL", name);
        if (!ok) ++failures;
    };

    TextSpec spec;
    spec.size = 14.f;
    auto addUnique = [&](int i) {
        return renderer.AddText(L"缓存文本 " + std::to_wstring(i), spec);
    };
    auto drawEmpty = [&]() {
        DrawList dl;
        dl.FillRect(renderer.ClientRect(), Color::Hex(0xFFF5F5F7));
        renderer.Draw(dl, renderer.ClientRect());
    };

    const uint32_t first = addUnique(0);
    check(first != 0 && first != 0xFFFFFFFFu && renderer.TextBounds(first).w > 0.f,
          "first text handle valid");

    const uint32_t epoch0 = renderer.TextEpoch();
    uint32_t last = first;
    for (int i = 1; i <= 10800; ++i) {
        last = addUnique(i);
        if (i % 12 == 0) drawEmpty();
    }
    drawEmpty();
    check(renderer.TextEpoch() > epoch0, "cache evicts in batches after limit");
    check(renderer.TextBounds(first).w == 0.f, "oldest handle invalid after eviction");
    check(renderer.TextBounds(last).w > 0.f, "recent handle remains valid");

    const uint32_t fresh = addUnique(20000);
    check(fresh > last, "handles stay monotonic and are not reused");
    check(renderer.TextBounds(fresh).w > 0.f, "new handle resolves to its own layout");

    // 同帧先拿到的句柄，在后续大量 AddText 和帧末淘汰后都应保持有效。
    const uint32_t inFrame = renderer.AddText(L"同帧句柄", spec);
    for (int i = 0; i < 600; ++i)
        renderer.AddText(L"同帧填充 " + std::to_wstring(i), spec);
    check(renderer.TextBounds(inFrame).w > 0.f, "same-frame handle survives before Draw");
    DrawList frameList;
    frameList.FillRect(renderer.ClientRect(), Color::Hex(0xFFF5F5F7));
    frameList.Text(inFrame, Rect(10.f, 10.f, 300.f, 24.f), Color::Hex(0xFF1B1B1B));
    renderer.Draw(frameList, renderer.ClientRect());
    check(renderer.TextBounds(inFrame).w > 0.f, "same-frame handle survives frame trim");

    // Input 缓存了文本句柄，epoch 变化后必须重建，否则光标会退回文本起点。
    Input input;
    input.AttachTheme(&theme);
    input.SetText(L"FileDeck 输入框文本");
    input.Measure(Size{ 320.f, 40.f }, &renderer);
    input.Arrange(Rect(20.f, 20.f, 320.f, 40.f));
    auto paintInput = [&]() {
        DrawList dl;
        dl.FillRect(renderer.ClientRect(), Color::Hex(0xFFF5F5F7));
        input.Paint(renderer, dl, input.Style());
        renderer.Draw(dl, renderer.ClientRect());
    };
    paintInput();
    const Rect caretBefore = input.CaretRect();
    check(caretBefore.x > 60.f, "input caret positioned from text layout");
    for (int i = 0; i < 9000; ++i)
        renderer.AddText(L"淘汰填充 " + std::to_wstring(i), spec);
    drawEmpty();
    paintInput();
    const Rect caretAfter = input.CaretRect();
    check(std::fabs(caretAfter.x - caretBefore.x) < 0.5f && caretAfter.x > 60.f,
          "input rebuilds cached handle after epoch change");

    // VirtualList 在滚动中反复重建槽位句柄，跨过多次缓存淘汰后仍能正常绘制。
    ScrollView scroll;
    auto* list = new VirtualList();
    list->AttachTheme(&theme);
    list->SetItemCount(400);
    list->SetRowHeight(28.f);
    list->SetTitleProvider([](int i) { return L"列表行 " + std::to_wstring(i); });
    scroll.SetContent(list);
    scroll.AttachTheme(&theme);
    scroll.Measure(Size{ 360.f, 220.f }, &renderer);
    scroll.Arrange(Rect(20.f, 100.f, 360.f, 220.f));
    auto paintList = [&]() {
        DrawList dl;
        dl.FillRect(renderer.ClientRect(), Color::Hex(0xFFF5F5F7));
        scroll.Paint(renderer, dl, scroll.Style());
        renderer.Draw(dl, renderer.ClientRect());
    };
    paintList();
    const uint32_t epochBeforeScroll = renderer.TextEpoch();
    for (int i = 0; i < 300; ++i) {
        scroll.ScrollTo((float)(i + 1) * 28.f);
        renderer.AddText(L"列表淘汰 " + std::to_wstring(i), spec);
        paintList();
    }
    check(list->LiveRows() <= 16, "virtual list reuses slots while cache evicts");
    check(renderer.TextEpoch() > epochBeforeScroll, "eviction occurred during virtual list scrolling");
    paintList();

    printf("text cache check: %d fail\n", failures);
    return failures == 0 ? 0 : 1;
}
