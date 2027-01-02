# XGStudio-cpp-UI-Pro

桌面 UI 控件库。主线面向 Windows 10/11，渲染核心是自研 **D3D11 + HLSL** 管线：圆角 / 描边 / 阴影走 SDF，
形状与文本走实例批处理，文字进字形图集；文本排版与光栅化仍用 DirectWrite（灰度抗锯齿 +
gamma 修正，方案参考 `lhecker/dwrite-hlsl`），绘制层不经过 Direct2D。窗口接
DirectComposition 合成交换链（per-pixel alpha），也支持完全离屏渲染。

仓库同时包含 Linux/Qt 6 后端源码 `src/linux/RendererLinux.cpp`（QPainter 绘制到 `QImage`），与 Windows 后端保持同一套 `Renderer` / `DrawList` 接口；Windows 预设不编译该文件，Linux 由 FileDeck `linux-edition` 的 CMake 编译，见下方「Linux / Qt 6 后端」。

不依赖 WinUI / XAML，核心零设计默认，预设包提供 Microsoft Fluent 2 一套设计语言。

严格按 Fluent 2 做像素级对齐：1px 描边吸设备像素中心、Type Ramp 16 档、Elevation 的
key + ambient 双层阴影、cubic-bezier 真解曲线、Mica / MicaAlt / Acrylic 材质，
ComboBox / Menu 采用贴附式浮层。

![组件画廊](docs/screenshots/gallery.png)

## 三条底线

1. **核心零默认**。库本体不内置任何设计值，只提供机制。`packs/fluent2` 是可选预设，
   删掉它核心照样能编译能跑。
2. **全部由使用者调节**。颜色、圆角、高度、阴影、动效、字体都能改，且能在运行时改。
3. **性能是硬指标**。脏区重绘 + 跨帧保留场景纹理 + 命令层 + 实例批处理，不允许为了
   省事退化成全量重绘。

## 现在有什么

控件逐个状态在 [`docs/plan/Controls.md`](docs/plan/Controls.md)，该清单可能落后于当前代码。

| 分组 | 内容 |
| --- | --- |
| 地基 | Text（换行 / 单行省略）/ Icon（10296 个常规 + 10420 个填充官方图标码位）/ Divider / Badge / Tag / Avatar / Skeleton / Spinner / Border / Image |
| 按钮 | Button 四变体（Primary / Secondary / Subtle / Transparent）/ ToggleButton / RepeatButton / DropDownButton / SplitButton / ToggleSplitButton / AppBarButton / AppBarToggleButton / AppBarSeparator / Link |
| 输入与字段 | Checkbox / Radio / Switch / Slider / Input / PasswordBox / NumberBox / AutoSuggestBox / ComboBox |
| 选择与浮层 | ComboBox / Menu / MenuBar / Popover / Dialog / ToolTip / MessageBar / CommandBarFlyout / ColorPicker / DatePicker / TimePicker / ColorFlyout / CalendarFlyout / TimeFlyout |
| 导航与结构 | TitleBar / AppWindowTitleBar / Nav / TabView / SelectorBar / BreadcrumbBar / Expander / PagerControl / PipsPager / ProgressBar / ProgressRing |
| 滚动与虚拟化 | ScrollView / VirtualList / **GridView**（网格虚拟化）/ **TreeView**（树节点虚拟化、展开折叠、键盘导航、多选、同级拖拽重排）/ **VirtualStack**（任意控件树虚拟化）/ **SectionPage**（整页即虚拟列表） |
| 布局 | **Panel** 父子布局地基 + StackPanel / Grid（Pixel / Auto / Star + 跨行跨列）/ WrapPanel / Canvas / Viewbox / MasonryPanel / FlexPanel |
| 材质 | Mica / MicaAlt 烘焙 + Acrylic 快照，深浅两套，SDF 自绘阴影 |

## 构建（Windows 主线）

要求 Windows 10/11、Visual Studio 2022（MSVC 19.4x）和 CMake 3.20+（使用预设需 3.25+）。
不需要 vcpkg，全部是系统库（`d3d11 dxgi dxguid dwrite dcomp dwmapi windowscodecs imm32`）。

### 直接用 Visual Studio 打开

安装「使用 C++ 的桌面开发」工作负载，勾选「适用于 Windows 的 C++ CMake 工具」。
双击根目录的 [XGStudio-cpp-UI-Pro.sln](XGStudio-cpp-UI-Pro.sln)，选择 `Debug | x64`
或 `Release | x64`，按 **F5** 构建并启动组件画廊。首次打开前无需手动运行 CMake。

根解决方案用一个只读的 Makefile 项目调用下方的 CMake 预设。源码可直接编辑，构建目标在
`CMakeLists.txt` 中维护。要单独调试 `XGUIDemo` 或自检工具，可在构建后打开
`.build-vs-debug` 或 `.build-vs-release` 下同名的 `.sln`，右键目标并设为启动项目。

`Source Files` 和 `Header Files` 按模块分组，`comp` 对应 `components`，`d3d` 对应渲染核心。
新增、移动或删除源码后，在根目录运行 `.\tools\update-vs-filters.ps1` 并重新加载项目即可刷新分组。

### 命令行构建

```powershell
cmake --preset vs2022-release
cmake --build --preset vs2022-release
ctest --preset vs2022-release
```

也可以使用 Ninja。使用 Ninja 时，建议从 Visual Studio 的 Developer PowerShell
启动命令行，确保 Windows SDK 的系统库路径已经载入：

```powershell
cmake -S . -B .build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build .build
```

安装库和 Fluent 2 预设包：

```powershell
cmake --install .build-vs-release --config Release --prefix .\package
```

安装后可以通过 `find_package(XGUI CONFIG REQUIRED)` 使用
`XGUI::xgui` 和 `XGUI::fluent2`。

产物：

| target | 是什么 |
| --- | --- |
| `xgui` | 核心库，默认静态（`-DXGUI_BUILD_SHARED=ON` 出 DLL） |
| `xguifluent2` | Fluent 2 预设包，独立编译单元 |
| `XGUIDemo` | 卡片网格 + 悬停抬升的最小演示（F5 重载 `theme.xml`） |
| `XGUIGallery` | 组件画廊，12 页：F1–F10 切前 10 页，后两页点侧栏，F12 保存 PNG |
| 自检 / 工具 | 见下方「自检工具」，全部默认构建 |

选项：`XGUI_BUILD_SHARED` / `XGUI_BUILD_DEMO` / `XGUI_STATIC_RUNTIME`（`/MT`）/
`XGUI_FLUENT_ICON_DIR`。

### Linux / Qt 6 后端

仓库包含 Qt 6 后端 `src/linux/RendererLinux.cpp`：在保持 `Renderer` / `DrawList` 公共 API 与 Fluent 2
控件不变的前提下，通过 QPainter 把同一套绘制命令输出到 `QImage`，窗口、输入法、剪贴板、拖放与
高分屏由 Qt 6（Core / Gui / Widgets / Svg）托管，不依赖 D3D11 / DirectWrite / DirectComposition。
`include/xgui/Platform.h` 提供跨平台文本编码、剪贴板与修饰键抽象，Windows 实现位于
`src/platform/PlatformWindows.cpp`。该后端不通过本仓库的 Windows 预设构建；Linux 构建、安装与测试
见 FileDeck `linux-edition` 的 `docs/LINUX.md`。

**图标字体是可选的**。官方字体不在仓库里，构建时从
[`fluentui-system-icons`](https://github.com/microsoft/fluentui-system-icons) 拷常规 / 填充两套
字体和码位表到 `XGUIGallery` 旁边：

```powershell
cmake -S . -B .build -G Ninja -DXGUI_FLUENT_ICON_DIR=D:/dev/GitHubClone/fluentui-system-icons/fonts
```

不给也行，`Icon` 会回落到 `Segoe MDL2 Assets` / UI Symbol，只是字形风格不一致。

## 五分钟上手

库只管三件事：把窗口接上渲染器、把控件挂上主题、每帧收集命令再画。

```cpp
#include "xgui/Renderer.h"
#include "xgui/Theme.h"
#include "xgui/packs/Fluent2.h"
#include "xgui/components/Button.h"

using namespace xgui;

Renderer r;
r.InitWindow(hwnd);            // D3D11 + DirectComposition 合成交换链，per-pixel alpha；也可 InitOffscreen

Theme theme;
ApplyFluent2(theme);           // 只写 Origin::Preset；深色用 ApplyFluent2Dark
theme.SetDark(false);          // 运行时切深浅

Button btn;
btn.AttachTheme(&theme);
btn.SetText(L"确定");

DrawList dl;
// 每帧：
dl.Reset();
btn.Measure(Size{ r.ClientRect().w, 1e6f }, &r);
btn.Arrange(Rect(24.f, 24.f, 96.f, 32.f));
btn.Paint(r, dl, btn.Style());
r.Draw(dl, r.ClientRect());
r.Present();
```

控件不碰设备，只往 `DrawList` 里塞 POD 命令（`Cmd { op, a, b, f[8], color }`）。
圆角 / 描边 / 投影在 HLSL 里按 SDF 实例批处理，文本经 DirectWrite 排版后烘进字形图集，
Mica / Acrylic 烘焙成纹理，帧循环里不新建 COM 对象。

## 主题：预设 < xml < 代码

同一 token 三处可写，取值按 `Origin::Preset(0) < Origin::Xml(1) < Origin::Code(2)`
分级，同源内后写覆盖先写。代码声明过的 token，xml 再改会被压制并告警一次。

```xml
<!-- theme.xml 放 exe 旁边，LoadXmlFile 加载；XGUIDemo 里 F5 重载 -->
<theme name="custom">
  <group name="card">
    <token name="radius" type="number" value="12"/>
  </group>
  <token name="surface.accent" type="color" value="#0F6CBD"/>
  <dark>                        <!-- 深色单独换色，几何与字号共用上面那份 -->
    <token name="surface.base" value="#202020"/>
    <token name="surface.card" value="#2B2B2B"/>
  </dark>
</theme>
```

`<group name="card">` 会给组内 token 自动加 `card.` 前缀，也可以直接写全名；
`type` 支持 `number` / `color` / `bool` / `text`（省略时按值推断）；`<dark>` 内写完整 token 名。
重载 xml 后整树标脏即可。

控件在样式版本变化时生成不可变快照（`StyleSnapshot`），绘制期只读快照，不在帧里查表
或比字符串。

主色可以派生出整套副色，并顺带算 WCAG 对比度：

```powershell
.\XGUIAccent "#0F6CBD"            # 默认浅色；--dark / --surface <底色> / --xml / --code
```

## 目录

```
include/xgui/            公开头：Renderer / DrawList / Control / Theme / Style / Popup / Elevation …
include/xgui/components/ 各控件头
include/xgui/Materials/  Mica / MicaAlt / Acrylic 的输入与配方
src/d3d/RenderCore.*     D3D11 渲染核心：设备、管线、HLSL（SDF / 实例批处理 / 字形图集）
src/linux/RendererLinux.cpp  Linux/Qt 6 后端：QPainter 绘制到 QImage（Windows 构建不编译）
src/platform/PlatformWindows.cpp  Windows 平台抽象：剪贴板、修饰键与文本编码
src/                     命令执行、文本、阴影、主题、配色、缓动、图标表
src/components/          控件实现，一个控件一个编译单元
src/Materials/           Mica / MicaAlt / Acrylic 的烘焙
packs/fluent2/           Fluent 2 预设包（Origin::Preset）
demo/                    XGUIDemo 与 XGUIGallery
tools/                   离屏自检、渲染切片与截图工具
docs/                    设计文档、计划、截图
```

## 自检工具

这个项目没有单元测试框架，取而代之的是一组"能自己跑、能断言、能出图"的可执行文件。
改完代码先跑一遍，比肉眼盯窗口快。

| 工具 | 干什么 |
| --- | --- |
| `XGUIRenderCheck` | 离屏画一帧出 PNG；同时校验 Type Ramp 行盒、圆角规则、曲线端点与单调性 |
| `XGUIDamageCheck` | 40 帧逐帧比对"局部重绘"与"整帧重绘"，逐像素必须一致 |
| `XGUIThemeCheck` | 35 项断言：级联优先级、xml 覆盖、代码压制告警、热重载、坏 token 隔离、深色块 |
| `XGUISectionProbe` | 离屏 40 段，验证虚拟化实例数恒定、锚点换算正确 |
| `XGUIGridViewCheck` | 离屏验证网格列数、行布局、滚动可见区和单元实例复用 |
| `XGUITreeViewCheck` | 离屏验证树层级、展开折叠、选择、多选、键盘导航和同级拖拽重排 |
| `XGUILayoutCheck` | 84 条布局断言：StackPanel / Grid 轨道与跨列 / WrapPanel 换行 / Canvas 原点 / Flex 居中·grow·换行 / Masonry 最矮列 / 嵌套坐标 |
| `XGUIStructureCheck` | 89 条结构断言：Expander 折叠 / 展开与顶开兄弟、BreadcrumbBar 折叠不越界、SelectorBar 胶囊落位与等宽、禁用不接指针 |
| `XGUIBtnProbe` | 14 项按钮观感断言：高 / 宽 / 被挤窄 / 极窄 / 大字号四种不合常规尺寸，并出 PNG |
| `XGUISlice` | D3D11 + HLSL 垂直切片独立验证：圆角 / 描边 / 阴影 SDF、字形图集、一次 DrawInstanced |
| `XGUICoreTest` | 直接驱动 `RenderCore`（不经过 `Renderer`），核对字形烘焙、实例数与场景纹理输出 |
| `XGUIAccent` | 配色派生与对比度标注 |

全部不创建可见窗口，在 CI 或无桌面环境下也能跑。画廊另有环境变量驱动的离屏截图与帧耗时
基准（`XGUI_SHOT_HIDDEN=1` 连窗口都不显示）：

```powershell
$env:XGUI_SHOT_PAGE='2'; $env:XGUI_SHOT_HIDDEN='1'; $env:XGUI_SHOT_BENCH='200'
$env:XGUI_SHOT_BENCH_FILE='.build\bench.txt'
.\XGUIGallery.exe
# page=2 controls=4 frames=200 avg=4.1ms worst=18.8ms draw=3.1ms build=1.1ms ...
```

其他截图用环境变量：`XGUI_SHOT_FILE` / `XGUI_SHOT_DARK` / `XGUI_SHOT_OPEN` /
`XGUI_SHOT_OPEN2` / `XGUI_SHOT_MENU` / `XGUI_SHOT_POP` / `XGUI_SHOT_SCROLL` /
`XGUI_SHOT_SCROLL2` / `XGUI_SHOT_RAW` / `XGUI_SHOT_TICKS`；`XGUI_TITLEBAR=0` 退回系统标题栏，
`XGUI_D3D_DEBUG=1` 开 D3D 调试层。

## 已知边界

诚实写在这里，免得别人踩进来才发现：

- **布局还没到"约束求解"这一档**。`Panel` + StackPanel / Grid / WrapPanel / Canvas /
  Viewbox / MasonryPanel / FlexPanel 可用，RelativePanel（相对约束）、
  VariableSizedWrapGrid 还没有；Flex 只有 grow 没有 shrink，Grid 的 auto 与星混合时是近似分摊。
  子控件也没有通用的对齐属性，只有 Grid 的 `SetCellStretch` 和 Flex 的 `SetAlign`。
- **无障碍只有元数据**（role / name / value / state / rect），UIA Provider 还没接。
- **FlipView / CommandBar 未做**；TreeView 已有树节点、展开折叠、缩进、虚拟化、键盘导航、
  基础多选和同级拖拽重排，暂不支持跨父节点拖放；GridView 已有固定单元格、行级虚拟化、
  键盘导航和基础多选，也还缺拖拽排序；
  导航类有 Nav、MenuBar、SelectorBar、TabView，但不是 WinUI
  NavigationView 的全量。
- **Expander 高度动画要父容器是 `Panel`**：折叠/展开过程中它每帧调
  `Panel::InvalidateChildLayout` 逐层往上重排，中间夹一个 `ScrollView` 就断了（它不是 `Panel`），
  那里的内容高度不会跟着更新。
- **BreadcrumbBar 折叠只是 `…` 标记**，还没有 WinUI 那种"点省略号弹出被折叠项"的浮层。
- **Text 支持换行和单行省略，但没有多行 `maxLines` 截断**；Image 没有 NineGrid。
- **浮层阴影是 12 层同心圆角 SDF 投影**（`Popup`），不再依赖 Direct2D 的 Shadow effect。
- `Types.h` 还留着 `d2d1.h` 和 `D2D()` 兼容转换辅助，库本体已不链接 d2d1。

## 文档

- [`docs/COMPONENTS.md`](docs/COMPONENTS.md) —— 组件与渲染核心说明
- [`docs/plan/README.md`](docs/plan/README.md) —— 现状底座、完成标准、工程要求、已知坑
- [`docs/plan/Controls.md`](docs/plan/Controls.md) —— 控件逐项状态
- [`docs/plan/Consistency.md`](docs/plan/Consistency.md) —— 所有控件共用的状态/绘制规格与体检表
- [`docs/plan/Containers.md`](docs/plan/Containers.md) —— 滚动与虚拟化的设计
- [`docs/plan/Layout.md`](docs/plan/Layout.md) —— Panel 与布局面板、滚动容器的轴
- [`docs/plan/Materials.md`](docs/plan/Materials.md) —— Mica / Acrylic 的配方与参数
- [`docs/PLAN.md`](docs/PLAN.md) —— 更早的设计文档：定位、接口约定、决策记录
- [`docs/plan/Changelog.md`](docs/plan/Changelog.md) —— 变更记录

 > `docs/PLAN.md` 和部分材质文档保留了 D2D 时代的历史决策记录；当前渲染核心已经切到
 > D3D11 + HLSL，正在逐篇同步其余说明。

## 许可

Apache License 2.0，见 [`LICENSE`](LICENSE)。
