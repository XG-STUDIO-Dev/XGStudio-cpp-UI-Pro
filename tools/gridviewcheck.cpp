// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Renderer.h"
#include "xgui/Theme.h"
#include "xgui/packs/Fluent2.h"

#include "xgui/components/Button.h"
#include "xgui/components/GridView.h"
#include "xgui/components/ScrollView.h"

#include <cmath>
#include <cstdio>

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

    ScrollView scroll;
    auto* grid = new GridView();
    grid->SetItemCount(100);
    grid->SetCellSize(120.f, 80.f);
    grid->SetGap(12.f);
    grid->SetCreator([](int) { return new Button(); });
    grid->SetBinder([](int index, Control* item) {
        auto* button = dynamic_cast<Button*>(item);
        if (button) {
            button->SetText(L"项目 " + std::to_wstring(index + 1));
            button->SetVariant(index % 3 == 0 ? "primary" :
                               (index % 3 == 1 ? "secondary" : "subtle"));
        }
    });
    scroll.SetContent(grid);
    scroll.AttachTheme(&theme);
    scroll.Measure(Size{ 600.f, 400.f }, &renderer);
    scroll.Arrange(Rect(20.f, 20.f, 600.f, 400.f));

    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        printf("%s %s\n", ok ? "PASS" : "FAIL", name);
        if (!ok) ++failures;
    };

    check(grid->ColumnCount() == 4, "four columns at 600 DIP");
    check(grid->RowCount() == 25, "twenty-five rows");
    check(std::fabs(grid->ContentHeight() - 2288.f) < 0.5f, "content height");
    check(grid->LiveCount() > 0 && grid->LiveCount() < grid->ItemCount(),
          "only visible cells are live");
    check(grid->FirstVisibleRow() == 0, "top row visible");

    grid->SetSelected(0);
    grid->OnKeyDown(VK_RIGHT);
    check(grid->Selected() == 1, "right key moves selection");
    grid->OnKeyDown(VK_DOWN);
    check(grid->Selected() == 5, "down key moves by a row");
    grid->OnKeyDown(VK_END);
    check(grid->Selected() == 99, "end key selects the last item");
    grid->OnKeyDown(VK_HOME);
    check(grid->Selected() == 0, "home key selects the first item");
    grid->SetMultiSelect(true);
    grid->SetSelection(1);
    grid->SetSelection(5, false, true);
    check(grid->SelectedItems().size() == 5 && grid->IsSelected(3),
          "shift range selects five items");
    grid->SetSelection(3, true, false);
    check(grid->SelectedItems().size() == 4 && !grid->IsSelected(3),
          "toggle selection removes one item");
    grid->SetMultiSelect(false);

    DrawList frame;
    frame.FillRect(Rect(0.f, 0.f, 640.f, 480.f), Color::Hex(0xFFF3F3F3));
    scroll.Paint(renderer, frame, scroll.Style());
    renderer.Draw(frame, renderer.ClientRect());
    renderer.SavePng(L"gridview.png");

    scroll.ScrollTo(800.f);
    frame.Reset();
    frame.FillRect(Rect(0.f, 0.f, 640.f, 480.f), Color::Hex(0xFFF3F3F3));
    scroll.Paint(renderer, frame, scroll.Style());
    renderer.Draw(frame, renderer.ClientRect());
    check(grid->FirstVisibleRow() > 0, "scroll moves visible rows");
    check(grid->LiveCount() < grid->ItemCount(), "scroll keeps virtualization");

    grid->SetSelected(42);
    check(grid->Selected() == 42, "selection accepts visible-range item");
    grid->ScrollToIndex(99);

    printf("gridview check: %d pass, %d fail, live=%d first=%d last=%d\n",
           14 - failures, failures, grid->LiveCount(), grid->FirstVisibleRow(),
           grid->LastVisibleRow());
    return failures == 0 ? 0 : 1;
}
