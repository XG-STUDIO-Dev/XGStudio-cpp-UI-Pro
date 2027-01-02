cmake_minimum_required(VERSION 3.20)
project(XGStudio-cpp-UI-Pro VERSION 0.2.0 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# XGStudio-cpp-UI-Pro —— D3D11 + HLSL + DirectWrite 自绘控件库（Fluent 2 预设）
#
# 选项：
#   XGUI_BUILD_SHARED   构建 DLL（默认静态库）
#   XGUI_BUILD_DEMO     构建演示程序（默认开）
#   XGUI_STATIC_RUNTIME MSVC 静态运行时（/MT）

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(XGUI_BUILD_SHARED "Build xgui as a shared library" OFF)
option(XGUI_BUILD_DEMO "Build the demo application" ON)
option(XGUI_STATIC_RUNTIME "Link the MSVC runtime statically (/MT)" OFF)
option(XGUI_PRECOMPILE_SHADERS "Compile HLSL shaders at build time with fxc (fallback: runtime)" ON)

# 运行时 D3DCompile 编译 4 个着色器入口约 300 ms，构建期用 fxc 预编译可省掉这段启动时间。
set(XGUI_PRECOMPILED_SHADERS OFF)
if(XGUI_PRECOMPILE_SHADERS)
    find_program(XGUI_FXC_EXECUTABLE NAMES fxc fxc.exe
        HINTS "$ENV{WindowsSdkVerBinPath}/x64" "$ENV{WindowsSdkDir}bin/x64")
    if(NOT XGUI_FXC_EXECUTABLE AND WIN32)
        file(GLOB _xgui_fxc_candidates LIST_DIRECTORIES false
            "C:/Program Files (x86)/Windows Kits/10/bin/*/x64/fxc.exe")
        if(_xgui_fxc_candidates)
            list(SORT _xgui_fxc_candidates)
            list(GET _xgui_fxc_candidates -1 XGUI_FXC_EXECUTABLE)
        endif()
    endif()
    if(XGUI_FXC_EXECUTABLE)
        set(XGUI_PRECOMPILED_SHADERS ON)
    else()
        message(STATUS "fxc not found; xgui shaders will be compiled at runtime")
    endif()
endif()

if(XGUI_PRECOMPILED_SHADERS)
    set(XGUI_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(XGUI_SHADER_BINARY "${XGUI_GENERATED_DIR}/ShadersBinary.h")
    add_custom_command(
        OUTPUT "${XGUI_SHADER_BINARY}"
        COMMAND "${CMAKE_COMMAND}"
            "-DSHADER_SRC=${CMAKE_CURRENT_SOURCE_DIR}/src/d3d/Shaders.h"
            "-DFXC=${XGUI_FXC_EXECUTABLE}"
            "-DOUT=${XGUI_SHADER_BINARY}"
            "-DWORKDIR=${XGUI_GENERATED_DIR}/shaders"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shaders.cmake"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/d3d/Shaders.h"
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shaders.cmake"
        COMMENT "Compiling xgui shaders"
        VERBATIM)
    add_custom_target(xgui_shaders DEPENDS "${XGUI_SHADER_BINARY}")
endif()

set(XGUI_SOURCES
    src/Gfx.cpp
    src/Paint.cpp
    src/Text.cpp
    src/Shadow.cpp
    src/d3d/RenderCore.cpp
    src/Elevation.cpp
    src/Easing.cpp
    src/Theme.cpp
    src/Style.cpp
    src/Control.cpp
    src/Panel.cpp
    src/IconSet.cpp
src/platform/PlatformWindows.cpp
    src/Palette.cpp
    src/Typography.cpp
    # M3 地基组件
    src/components/Text.cpp
    src/components/Icon.cpp
    src/components/Divider.cpp
    src/components/Badge.cpp
    src/components/Tag.cpp
    src/components/Avatar.cpp
    src/components/Skeleton.cpp
    src/components/Spinner.cpp
    # M4 输入组件
    src/components/Button.cpp
    src/components/Link.cpp
    src/components/Checkbox.cpp
    src/components/Radio.cpp
    src/components/Switch.cpp
    src/components/Slider.cpp
    src/components/Input.cpp
    src/components/Buttons.cpp
    src/components/Fields.cpp
    src/components/Pickers.cpp
    src/components/Nav.cpp
    # M4-c 浮层与选择
    src/Popup.cpp
    src/components/Menu.cpp
    src/components/ComboBox.cpp
    src/components/ToolTip.cpp
    src/components/MessageBar.cpp
    # M4-d 三段式对话框 / 通用浮层容器
    src/components/Dialog.cpp
    src/components/Popover.cpp
    # 组 A 补齐：命令条按钮、进度
    src/components/AppBar.cpp
    src/components/Progress.cpp
    # 组 B：位图管道与装饰壳
    src/Bitmap.cpp
    src/components/Image.cpp
    # 组 F / I：滚动容器与虚拟化列表
    src/components/ScrollView.cpp
    src/components/VirtualList.cpp
    src/components/VirtualStack.cpp
    src/components/GridView.cpp
    src/components/TreeView.cpp
    src/components/StackPanel.cpp
    src/components/Panels.cpp
    src/components/Expander.cpp
    src/components/BreadcrumbBar.cpp
    src/components/SelectorBar.cpp
    src/components/SectionPage.cpp
    # 窗口壳与分页
    src/components/TitleBar.cpp
    src/components/Paging.cpp
    src/components/MenuBar.cpp
    src/components/TabView.cpp
    src/components/CommandBarFlyout.cpp
    # 材质：数据层 + Mica / MicaAlt / Acrylic 各自的输入与烘焙
    src/Materials/Material.cpp
    src/Materials/Mica/Mica.cpp
    src/Materials/MicaAlt/MicaAlt.cpp
    src/Materials/Acrylic/Acrylic.cpp)

if (XGUI_BUILD_SHARED)
    add_library(xgui SHARED ${XGUI_SOURCES})
    target_compile_definitions(xgui PUBLIC XGUI_DLL)
    target_compile_definitions(xgui PRIVATE XGUI_EXPORTS)
    target_compile_options(xgui PRIVATE /wd4251)
else()
    add_library(xgui STATIC ${XGUI_SOURCES})
endif()

add_library(XGUI::xgui ALIAS xgui)

target_compile_features(xgui PUBLIC cxx_std_17)
target_include_directories(xgui PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
# 内部头（src/d3d）只给库自己用
target_include_directories(xgui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_compile_definitions(xgui PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(xgui PRIVATE /utf-8 /W3 /permissive-)
if(XGUI_PRECOMPILED_SHADERS)
    add_dependencies(xgui xgui_shaders)
    target_compile_definitions(xgui PRIVATE XGUI_PRECOMPILED_SHADERS=1)
    target_include_directories(xgui PRIVATE "${XGUI_GENERATED_DIR}")
endif()
if (XGUI_STATIC_RUNTIME)
    target_compile_options(xgui PRIVATE /MT)
endif()

target_link_libraries(xgui PUBLIC d3d11 dxgi dxguid dwrite dcomp dwmapi windowscodecs imm32)

# ---- 设计语言预设包：与核心平级，可整包不链接 ----
add_library(xguifluent2 STATIC packs/fluent2/Pack.cpp)
add_library(XGUI::fluent2 ALIAS xguifluent2)
set_target_properties(xguifluent2 PROPERTIES EXPORT_NAME fluent2)
target_link_libraries(xguifluent2 PUBLIC XGUI::xgui)
target_include_directories(xguifluent2 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_definitions(xguifluent2 PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(xguifluent2 PRIVATE /utf-8 /W3 /permissive-)

set_target_properties(xgui PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    DEBUG_POSTFIX d)

if (XGUI_BUILD_DEMO)
    add_executable(XGUIDemo WIN32 demo/main.cpp)
    target_link_libraries(XGUIDemo PRIVATE XGUI::xgui XGUI::fluent2)
    target_compile_definitions(XGUIDemo PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(XGUIDemo PRIVATE /utf-8 /W3 /permissive-)

    # 组件画廊：M3 地基组件的可视化验收页
    add_executable(XGUIGallery WIN32 demo/gallery.cpp)
    target_link_libraries(XGUIGallery PRIVATE XGUI::xgui XGUI::fluent2)
    target_compile_definitions(XGUIGallery PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(XGUIGallery PRIVATE /utf-8 /W3 /permissive-)

    # 官方 Fluent 图标字体：从本地 fluentui-system-icons 仓库拷到 exe 旁
    set(XGUI_FLUENT_ICON_DIR "D:/dev/GitHubClone/fluentui-system-icons/fonts" CACHE PATH
        "Path to fluentui-system-icons/fonts (optional)")
    if (EXISTS "${XGUI_FLUENT_ICON_DIR}/FluentSystemIcons-Regular.ttf")
        add_custom_command(TARGET XGUIGallery POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${XGUI_FLUENT_ICON_DIR}/FluentSystemIcons-Regular.ttf"
                    "$<TARGET_FILE_DIR:XGUIGallery>/icons.ttf"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${XGUI_FLUENT_ICON_DIR}/FluentSystemIcons-Regular.json"
                    "$<TARGET_FILE_DIR:XGUIGallery>/icons.json"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${XGUI_FLUENT_ICON_DIR}/FluentSystemIcons-Filled.ttf"
                    "$<TARGET_FILE_DIR:XGUIGallery>/icons-filled.ttf"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${XGUI_FLUENT_ICON_DIR}/FluentSystemIcons-Filled.json"
                    "$<TARGET_FILE_DIR:XGUIGallery>/icons-filled.json"
            COMMENT "copying Fluent icon fonts + codepoint maps next to XGUIGallery")
    endif()

    # 演示用素材（头像位图等）：拷到 exe 旁，画廊按相对路径 "assets/xxx.png" 取
    add_custom_command(TARGET XGUIGallery POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:XGUIGallery>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/demo/assets"
                "$<TARGET_FILE_DIR:XGUIGallery>/assets"
        COMMENT "copying demo assets next to XGUIGallery")

    # 离屏渲染自检：不创建窗口，画一帧输出 PNG
    add_executable(XGUIRenderCheck tools/rendercheck.cpp)
    target_link_libraries(XGUIRenderCheck PRIVATE XGUI::xgui)
    target_compile_definitions(XGUIRenderCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_compile_options(XGUIRenderCheck PRIVATE /utf-8 /W3 /permissive-)
endif()

# 增量重绘自检：逐帧比对局部重绘与整帧重绘
add_executable(XGUIDamageCheck tools/damagecheck.cpp)
target_link_libraries(XGUIDamageCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_options(XGUIDamageCheck PRIVATE /utf-8 /W3 /permissive-)

# 配色工具：主色 → 整套副色（可直接输出 theme.xml / C++ 片段）
add_executable(XGUIAccent tools/accent.cpp)
target_link_libraries(XGUIAccent PRIVATE XGUI::xgui)
target_compile_options(XGUIAccent PRIVATE /utf-8 /W3 /permissive-)

# 主题层自检：不需要窗口
add_executable(XGUIThemeCheck tools/themecheck.cpp)
target_link_libraries(XGUIThemeCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_options(XGUIThemeCheck PRIVATE /utf-8 /W3 /permissive-)

# SectionPage 自检：离屏画 40 段，看实例数与布局
add_executable(XGUISectionProbe tools/sectionprobe.cpp)
target_link_libraries(XGUISectionProbe PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_options(XGUISectionProbe PRIVATE /utf-8 /W3 /permissive-)

# GridView 自检：固定网格单元、行级可视区和实例复用
add_executable(XGUIGridViewCheck tools/gridviewcheck.cpp)
target_link_libraries(XGUIGridViewCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUIGridViewCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUIGridViewCheck PRIVATE /utf-8 /W3 /permissive-)

# TreeView 自检：树结构、展开折叠、缩进、选择和键盘导航
add_executable(XGUITreeViewCheck tools/treeviewcheck.cpp)
target_link_libraries(XGUITreeViewCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUITreeViewCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUITreeViewCheck PRIVATE /utf-8 /W3 /permissive-)

# 布局自检：Panel / StackPanel / Grid / WrapPanel / Canvas 的数值断言
add_executable(XGUILayoutCheck tools/layoutcheck.cpp)
target_link_libraries(XGUILayoutCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUILayoutCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUILayoutCheck PRIVATE /utf-8 /W3 /permissive-)

# 结构类控件自检：Expander / BreadcrumbBar / SelectorBar 的尺寸与折叠断言
add_executable(XGUIStructureCheck tools/structurecheck.cpp)
target_link_libraries(XGUIStructureCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUIStructureCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUIStructureCheck PRIVATE /utf-8 /W3 /permissive-)

# 大按钮观感探针：高/宽/被挤窄/大字号四种不合常规尺寸，出 PNG 肉眼核对
add_executable(XGUIBtnProbe tools/btnprobe.cpp)
target_link_libraries(XGUIBtnProbe PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUIBtnProbe PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUIBtnProbe PRIVATE /utf-8 /W3 /permissive-)

# 渲染重构切片：D3D11 + HLSL + DirectWrite，不碰 Direct2D。
# 圆角/描边/阴影走 SDF，文字烘字形图集，整屏一次 DrawInstanced。
add_executable(XGUISlice tools/slice/slice.cpp)
target_link_libraries(XGUISlice PRIVATE d3d11 dxgi dwrite d3dcompiler windowscodecs)
target_compile_definitions(XGUISlice PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUISlice PRIVATE /utf-8 /W3 /permissive-)

# 新核心的离屏验证：直接驱动 RenderCore，不经过 Renderer
add_executable(XGUICoreTest tools/coretest/coretest.cpp src/d3d/RenderCore.cpp)
target_include_directories(XGUICoreTest PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(XGUICoreTest PRIVATE d3d11 dxgi dxguid dwrite dcomp windowscodecs)
target_compile_definitions(XGUICoreTest PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUICoreTest PRIVATE /utf-8 /W3 /permissive-)
if(XGUI_PRECOMPILED_SHADERS)
    add_dependencies(XGUICoreTest xgui_shaders)
    target_compile_definitions(XGUICoreTest PRIVATE XGUI_PRECOMPILED_SHADERS=1)
    target_include_directories(XGUICoreTest PRIVATE "${XGUI_GENERATED_DIR}")
endif()

# 文本缓存自检：分批淘汰、句柄单调、同帧句柄有效与 Input/VirtualList 重建
add_executable(XGUITextCacheCheck tools/textcachecheck.cpp)
target_link_libraries(XGUITextCacheCheck PRIVATE XGUI::xgui XGUI::fluent2)
target_compile_definitions(XGUITextCacheCheck PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_compile_options(XGUITextCacheCheck PRIVATE /utf-8 /W3 /permissive-)

if (BUILD_TESTING)
    add_test(NAME XGUI.DamageCheck COMMAND XGUIDamageCheck)
    add_test(NAME XGUI.TextCacheCheck COMMAND XGUITextCacheCheck)
    add_test(NAME XGUI.ThemeCheck COMMAND XGUIThemeCheck)
    add_test(NAME XGUI.SectionProbe COMMAND XGUISectionProbe)
    add_test(NAME XGUI.GridViewCheck COMMAND XGUIGridViewCheck)
    add_test(NAME XGUI.TreeViewCheck COMMAND XGUITreeViewCheck)
    add_test(NAME XGUI.LayoutCheck COMMAND XGUILayoutCheck)
    add_test(NAME XGUI.StructureCheck COMMAND XGUIStructureCheck)
    add_test(NAME XGUI.ButtonProbe COMMAND XGUIBtnProbe)
    add_test(NAME XGUI.Slice COMMAND XGUISlice)
    add_test(NAME XGUI.CoreTest COMMAND XGUICoreTest)
    add_test(NAME XGUI.Accent COMMAND XGUIAccent "#0F6CBD")
    if (TARGET XGUIRenderCheck)
        add_test(NAME XGUI.RenderCheck COMMAND XGUIRenderCheck)
    endif()
endif()

set(XGUI_INSTALL_CMAKEDIR "${CMAKE_INSTALL_LIBDIR}/cmake/XGUI")

install(TARGETS xgui xguifluent2
    EXPORT XGUITargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

configure_package_config_file(
    cmake/XGUIConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/XGUIConfig.cmake"
    INSTALL_DESTINATION ${XGUI_INSTALL_CMAKEDIR})
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/XGUIConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

install(EXPORT XGUITargets
    FILE XGUITargets.cmake
    NAMESPACE XGUI::
    DESTINATION ${XGUI_INSTALL_CMAKEDIR})
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/XGUIConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/XGUIConfigVersion.cmake"
    DESTINATION ${XGUI_INSTALL_CMAKEDIR})
