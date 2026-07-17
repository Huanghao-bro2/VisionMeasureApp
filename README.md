# VisionMeasureApp — 工业尺寸测量上位机 V0.1

基于 **C++17 + Qt 6 + HALCON** 的工业尺寸测量上位机。V0.1 实现"找直线工具"的完整链路：
图像加载 → ROI 卡尺边缘提取 → 直线拟合 → 结果显示，并预置测量项 / OK-NG 判定框架。

> 详细设计见 [`docs/工业尺寸测量上位机 V0.1 详细设计说明文档（优化版）.md`](docs/)。

## 目录结构（对齐设计文档 §7）

工程根即仓库根目录（`d:\Upper_Computer`），CMake 目标名为 `VisionMeasureApp`：

```
<项目根>/
├── CMakeLists.txt
├── CMakePresets.json         # CMake 预设：Debug / Release（Ninja + MSVC）
├── README.md
├── .vscode/                  # VSCode 调试配置（launch / tasks / settings）
├── cmake/FindHALCON.cmake     # 定位 HALCON 头 / 库
├── docs/                      # 设计说明文档
├── projects/                  # 各测量项目（project.json / images / logs / results）
├── resources/
│   ├── icons/
│   └── qss/app_style.qss      # 全局样式
├── src/
│   ├── main.cpp
│   ├── app/                   # 主窗口 + VisionController
│   ├── ui/                    # 图像视图 / 工具树 / 参数面板 / 结果表 / 日志
│   ├── domain/                # 数据结构
│   ├── tools/                 # 视觉工具（i_vision_tool / line_measure_tool）
│   ├── manager/               # image / tool / feature / process / measurement / project
│   ├── measure/               # geometry_calculator / judge_engine
│   ├── halcon/                # 图像转换 / 异常工具
│   ├── storage/               # 项目 JSON 存取
│   └── common/                # 常量 / 日志 / ID 生成 / 配置
└── tests/                     # 单元测试 + HALCON 许可自检
```

## 环境依赖

| 组件 | 版本 |
|---|---|
| 编译器 | MSVC 2022 (VS Build Tools) |
| Qt | 6.10.2 msvc2022_64 (`D:/QT/6.10.2/msvc2022_64`) |
| HALCON | 25.11 Progress (`D:/Halconinstall/HALCON-25.11-Progress`) |
| CMake | 3.30+ |
| Ninja | `D:/QT/Tools/Ninja/ninja.exe` |

如安装路径不同，改 `CMakePresets.json` 里的 `CMAKE_PREFIX_PATH` / `CMAKE_MAKE_PROGRAM`，或在 CMake 配置时用 `-D` 覆盖。

## 构建与调试（VSCode，推荐）

需要扩展：**CMake Tools** + **C/C++**。

1. VSCode 打开文件夹 `d:\Upper_Computer`。
2. 底部状态栏选择 CMake 预设 **Debug (Ninja/MSVC)** 或 **Release (Ninja/MSVC)**（读自 `CMakePresets.json`）。
3. 按 **F5** 构建并调试（断点生效），或点状态栏 🐞 图标调试当前目标。

`.vscode/launch.json` 用 `${command:cmake.launchTargetPath}` 自动定位产物，并把 HALCON
`bin/x64-win64` 注入 `PATH`，程序方能加载 `halcon.dll`。

## 构建与运行（命令行）

在 **x64 Native Tools Command Prompt for VS 2022**（或已进入 VS DevShell 的终端）中：

```powershell
# 配置 + 构建（Debug 预设；Release 换成 release）
cmake --preset debug
cmake --build --preset debug

# 运行：先把 HALCON DLL 目录加入 PATH，再启动
$env:PATH = "D:\Halconinstall\HALCON-25.11-Progress\bin\x64-win64;" + $env:PATH
./build/VisionMeasureApp.exe
```

`windeployqt` 会在构建后自动部署对应 Debug / Release 的 Qt 运行时到 `build/`。

## 测试

`tests/` 下为可独立编译的检查程序：

- `geometry_calculator_test.cpp` — 纯几何计算（距离 / 半径 / 直径 / 点线距），无 Qt/HALCON 依赖。
- `judge_engine_test.cpp` — OK/NG 公差判定逻辑，无 Qt/HALCON 依赖。
- `line_measure_tool_test.cpp` — 找直线工具元数据单测 + 集成路径骨架（`run()` 需 HALCON 运行时与夹具图像）。
- `license_check.cpp` — HALCON 运行时许可自检：读一张图，成功即许可可用。

各文件头部注释给出了独立编译命令。

## HALCON 许可说明

运行时许可与采集接口许可（CTI）相互独立。本机许可经 `license_check` 验证可用
（读取样例图成功），许可可能来自 CodeMeter 加密狗或系统级注册，不一定以文件形式存在于
HALCON `license/` 目录中。
