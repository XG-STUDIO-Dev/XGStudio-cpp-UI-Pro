// Copyright 2026 XGstudio
// SPDX-License-Identifier: Apache-2.0

#include "xgui/Renderer.h"
#include "xgui/Theme.h"
#include "xgui/packs/Fluent2.h"

#include "xgui/components/ScrollView.h"
#include "xgui/components/TreeView.h"

#include <cmath>
#include <cstdio>

using namespace xgui;

int wmain() {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    Renderer renderer;
    if (!renderer.InitOffscreen(720, 520, 96.f)) {
        printf("renderer init failed\n");
        return 1;
    }

    Theme theme;
    ApplyFluent2(theme);

    TreeView tree;
    tree.AttachTheme(&theme);
    tree.SetRowHeight(32.f);
    tree.SetIndent(20.f);
    tree.SetMultiSelect(true);
    tree.SetNodes({
        { 1, -1, L"项目", true, false },
        { 2, 1, L"源代码", true, false },
        { 3, 2, L"include", false, false },
        { 4, 2, L"src", false, false },
        { 5, 1, L"文档", false, false },
        { 6, -1, L"工具", false, false },
    });

    int failures = 0;
    auto check = [&](bool ok, const char* name) {
        printf("%s %s\n", ok ? "PASS" : "FAIL", name);
        if (!ok) ++failures;
    };

    check(tree.VisibleCount() == 6, "expanded tree flattens all nodes");
    check(tree.ContentHeight() == 192.f, "content height matches visible rows");
    check(tree.VisibleNodes()[2].depth == 2, "nested node has depth two");

    tree.SetExpanded(2, false);
    check(tree.VisibleCount() == 4, "collapse hides descendants");
    check(tree.ContentHeight() == 128.f, "collapse updates content height");
    tree.SetExpanded(2, true);

    tree.SetSelected(3);
    tree.SetSelection(5, false, true);
    check(tree.SelectedNodes().size() == 3 && tree.IsSelected(4),
          "shift selects a visible range");
    tree.SetSelection(4, true, false);
    check(tree.SelectedNodes().size() == 2 && !tree.IsSelected(4),
          "toggle removes one selected node");

    tree.SetSelected(1);
    tree.OnKeyDown(VK_RIGHT);
    check(tree.Selected() == 2, "right key enters expanded child");
    tree.OnKeyDown(VK_LEFT);
    check(tree.Selected() == 2 && !tree.IsExpanded(2), "left key collapses expanded node");
    tree.OnKeyDown(VK_LEFT);
    check(tree.Selected() == 1, "left key returns to parent");
    tree.OnKeyDown(VK_RIGHT);
    tree.OnKeyDown(VK_RIGHT);
    check(tree.IsSelected(2) && tree.IsExpanded(2), "right key expands and enters child");

    tree.Arrange(Rect(0.f, 0.f, 520.f, 300.f));
    const int beforeDrag = tree.VisibleNodes()[2].id;
    tree.SetDragReorderEnabled(false);
    tree.OnPointerDown(Point(100.f, 2.f * 36.f + 18.f));
    tree.OnPointerMove(Point(100.f, 3.f * 36.f + 18.f));
    tree.OnPointerUp(Point(100.f, 3.f * 36.f + 18.f));
    check(tree.VisibleNodes()[2].id == beforeDrag, "drag reorder can be disabled");

    tree.SetDragReorderEnabled(true);
    bool reordered = false;
    tree.SetOnReordered([&](TreeView::NodeId id, TreeView::NodeId parent, int index) {
        reordered = id == 3 && parent == 2 && index == 1;
    });
    tree.OnPointerDown(Point(100.f, 2.f * 36.f + 18.f));
    tree.OnPointerMove(Point(100.f, 3.f * 36.f + 18.f));
    tree.OnPointerUp(Point(100.f, 3.f * 36.f + 18.f));
    check(tree.VisibleNodes()[2].id == 4 && tree.VisibleNodes()[3].id == 3,
          "drag reorder swaps sibling order");
    check(reordered, "reorder callback reports new sibling index");

    ScrollView scroll;
    auto* content = new TreeView();
    content->AttachTheme(&theme);
    std::vector<TreeView::Node> many;
    many.reserve(200);
    for (int i = 0; i < 200; ++i)
        many.push_back(TreeView::Node{ 1000 + i, -1, L"节点 " + std::to_wstring(i), false, false });
    content->SetNodes(std::move(many));
    content->SetRowHeight(32.f);
    scroll.SetContent(content);
    scroll.AttachTheme(&theme);
    scroll.Measure(Size{ 680.f, 440.f }, &renderer);
    scroll.Arrange(Rect(20.f, 20.f, 680.f, 440.f));

    DrawList frame;
    frame.FillRect(Rect(0.f, 0.f, 720.f, 520.f), Color::Hex(0xFFF3F3F3));
    scroll.Paint(renderer, frame, scroll.Style());
    renderer.Draw(frame, renderer.ClientRect());
    renderer.SavePng(L"treeview.png");
    check(content->VisibleCount() == 200 && content->FirstVisible() == 0 &&
              content->LastVisible() < content->VisibleCount(),
          "only visible tree rows are painted");
    scroll.ScrollTo(2000.f);
    frame.Reset();
    frame.FillRect(Rect(0.f, 0.f, 720.f, 520.f), Color::Hex(0xFFF3F3F3));
    scroll.Paint(renderer, frame, scroll.Style());
    renderer.Draw(frame, renderer.ClientRect());
    check(content->FirstVisible() > 0 && content->LastVisible() < content->VisibleCount(),
          "tree virtualization follows scrolling");

    printf("treeview check: %d pass, %d fail, visible=%d\n",
           17 - failures, failures, tree.VisibleCount());
    return failures == 0 ? 0 : 1;
}
