# AGENTS.md

## 项目简介

这是一个个人维护的开源项目，采用 Apache License 2.0 发布。项目名称为
`XGStudio-cpp-UI-Pro`，目标是提供一个面向 Windows 桌面应用的 C++ 自绘 UI
控件库。

项目目前以 Windows 10/11、Visual Studio 2022、CMake 和 C++17 为主要开发环境。
它不依赖 WinUI、XAML 或 vcpkg。

## 技术概况

- 渲染核心使用 Direct3D 11、HLSL、DirectWrite 和 DirectComposition。
- 仓库包含 Linux/Qt 6 后端（`src/linux/RendererLinux.cpp`）与跨平台抽象 `include/xgui/Platform.h`：保持 `Renderer` / `DrawList` API 一致，绘制到 `QImage`，窗口与输入由 Qt 托管；Windows 默认构建不编译 Linux 后端，Windows 平台实现位于 `src/platform/PlatformWindows.cpp`。修改共享控件时不要写死 Windows 类型。
- 圆角、描边、阴影等图形主要通过 SDF 和实例批处理绘制。
- 文本由 DirectWrite 排版，并烘焙到字形图集。
- 支持窗口渲染和离屏渲染。
- 核心库保持零设计默认，`packs/fluent2` 提供可选的 Microsoft Fluent 2 主题预设。
- 主题支持预设、XML 和代码覆盖，也支持运行时切换深浅色。
- 项目包含组件画廊以及多个离屏渲染、布局、主题、结构和性能自检工具。

## 目录概况

- `include/xgui/`：公开头文件。
- `src/`：核心渲染、主题、布局和控件实现。
- `src/d3d/`：D3D11/HLSL 渲染核心。
- `src/linux/`：Linux/Qt 6 后端（Windows 构建不编译）。
- `src/platform/`：平台抽象实现（Windows 剪贴板/修饰键/文本编码）。
- `src/components/`：各类 UI 控件。
- `packs/fluent2/`：Fluent 2 主题预设。
- `demo/`：演示程序和组件画廊。
- `tools/`：离屏自检、截图和调试工具。
- `docs/`：设计文档、计划、控件状态和截图。

## 开发注意事项

- 先阅读 `README.md` 和 `docs/plan/` 中与任务相关的文档。
- 修改渲染、布局或控件后，应优先运行对应的自检工具，并关注像素级输出和脏区重绘结果。
- 新控件的颜色、字号、圆角、间距和动效应优先接入主题令牌，避免在绘制代码中写死设计值。
- 动画应复用项目已有的 `Motion`、`Easing` 和主题曲线机制。
- 不要把构建目录、IDE 缓存或临时截图提交到仓库。
- 保持核心库与 Fluent 2 预设包之间的边界，核心库不应强制依赖某个设计语言。

## 当前项目方向

基础控件、布局面板、浮层、虚拟化、主题系统和 D3D11 渲染核心已经具备较完整的基础。
后续工作优先考虑工程稳定性、自动化验证、构建流程、文档同步，以及在现有虚拟化基础上
继续完善集合类控件和无障碍能力。
