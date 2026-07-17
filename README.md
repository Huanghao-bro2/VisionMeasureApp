# VisionMeasureApp

基于 **C++17、Qt 6 与 HALCON** 的工业二维尺寸测量上位机。项目以“一个项目对应一个物料/产品型号”为核心组织方式，支持配置视觉工具、创建测量项、执行公差判定，并将参数保存为可复用的项目配方。

> 当前版本：**0.5.0**。这是一个持续开发中的工程项目，尚未包含相机、PLC、MES、账号权限等产线集成功能。

## 已实现功能

- 项目管理：新建、打开、保存、另存为、最近项目、未保存修改提示。
- 图像交互：加载常见图像格式、缩放、适应窗口、原始尺寸、右键拖动平移。
- 视觉工具：
  - 找直线：旋转矩形 ROI、卡尺边缘提取、直线拟合；
  - 找圆：圆形 ROI、径向卡尺、圆拟合；
  - 找一对边：成对卡尺、双直线拟合与边距计算。
- 测量与判定：线线距离、两线夹角、圆半径/直径、圆心距、线到圆心距离、一对边距离，以及 OK/NG 公差判定。
- 参数与结果：工具参数自动应用、参数保存、单工具/全流程运行、结果表与图像叠加显示。
- 稳定性保护：项目 JSON 原子写入、项目完整性校验、异步全流程执行、异常保护与取消接口。

## 架构概览

```text
Qt UI
  └─ VisionController
       ├─ ProjectManager / ProjectValidator
       ├─ ToolManager + ToolFactory + IVisionTool
       ├─ ToolExecutionService
       ├─ ToolParameterService / ToolPresentationService
       ├─ MeasurementManager + IMeasurementCalculator
       └─ ProjectStorage / JsonStorageUtil
```

- `tools/`：视觉工具的统一接口及 HALCON 算法实现。
- `measure/`：测量计算器接口、几何计算和 OK/NG 判定。
- `manager/`：项目、工具、特征、测量项和流程执行管理。
- `ui/`：图像显示、参数面板、工具树、结果和日志界面。
- `storage/`：`project.json` 的序列化、校验和原子保存。

## 目录结构

```text
.
├── cmake/                 # CMake 查找模块（含 HALCON）
├── docs/                  # 设计文档
├── resources/             # QSS 与 SVG 图标
├── src/
│   ├── app/               # 主窗口、控制器与 UI 适配服务
│   ├── common/            # 常量、日志、ID 生成器
│   ├── domain/            # 领域数据结构
│   ├── halcon/            # HALCON/Qt 图像转换与异常封装
│   ├── manager/           # 项目、工具、流程与校验服务
│   ├── measure/           # 测量计算与判定
│   ├── storage/           # 项目 JSON 存储
│   ├── tools/             # 视觉工具接口与实现
│   └── ui/                # Qt 界面组件
└── tests/                 # 单元测试与 HALCON 许可诊断
```

运行时项目数据默认保存在 `D:/Upper_Computer/projects`。该目录含配方、图像、日志和结果，已被 Git 忽略，不会上传到仓库。

## 环境要求

| 组件 | 要求 |
|---|---|
| 操作系统 | Windows 10/11 x64 |
| 编译器 | MSVC 2022 x64 |
| CMake | 3.20 或更高版本 |
| Qt | Qt 6（`msvc2022_64` 套件） |
| HALCON | HALCON 25.11 或兼容的 C++ x64 安装 |

HALCON C++ 库需要使用 MSVC 工具链编译；不支持 MinGW 与 HALCON C++ ABI 混用。

## 构建

在 **x64 Native Tools Command Prompt for VS 2022** 或已加载 MSVC 环境的 PowerShell 中执行。请将以下路径替换为你的安装目录：

```powershell
$env:HALCONROOT = "D:/MVTec/HALCON-25.11"
cmake -S . -B build `
  -DCMAKE_PREFIX_PATH="D:/Qt/6.10.2/msvc2022_64"

cmake --build build --config Debug
```

`cmake/FindHALCON.cmake` 优先读取环境变量 `HALCONROOT`，否则使用工程内的默认路径。若安装在其他位置，请先设置环境变量：

```powershell
$env:HALCONROOT = "D:/MVTec/HALCON-25.11"
```

构建完成后，程序位于：

```text
build/Debug/VisionMeasureApp.exe
```

运行程序时，HALCON 的运行时 DLL 目录必须位于 `PATH` 中。例如：

```powershell
$env:PATH = "D:/MVTec/HALCON-25.11/bin/x64-win64;" + $env:PATH
./build/Debug/VisionMeasureApp.exe
```

## 测试

```powershell
cmake --build build --config Debug --target ALL_BUILD
ctest --test-dir build -C Debug --output-on-failure
```

当前测试覆盖：

- 几何计算；
- OK/NG 判定；
- 找直线、找一对边工具的基础行为；
- 项目完整性校验。

另提供 `license_check` 目标，用于检查本机 HALCON 运行时/许可环境：

```powershell
cmake --build build --config Debug --target license_check
./build/tests/Debug/license_check.exe
```

## 项目文件

每个项目目录包含 `project.json`，其中记录：

- 项目名称和产品信息；
- 工具、ROI 与工具参数；
- 测量项、输入特征、标称值和公差；
- 项目目录内的 `images/`、`logs/`、`results/` 子目录。

保存采用原子写入，降低异常退出导致配置文件损坏的风险。运行全部前会校验工具/特征/测量项的引用与类型匹配关系。

## 开发约定

- 新视觉工具实现 `IVisionTool`，并在 `ToolFactory` 注册创建逻辑；
- 新测量类型实现 `IMeasurementCalculator`，由测量计算器注册表分派；
- 不提交 `build/`、本机配置、项目图像、运行结果、日志或 HALCON 许可证；
- 提交前建议运行完整测试集。

## 路线图

- [ ] 停止运行按钮与运行进度反馈；
- [ ] 工具/测量项依赖关系可视化；
- [ ] 项目文件版本迁移；
- [ ] 相机采集、PLC 与 MES 接口；
- [ ] 操作员/工程师权限和审计记录；
- [ ] 产线运行记录与统计分析。

## 许可证

本仓库暂未附带开源许可证。公开使用、复制或二次分发前，请先与项目维护者确认授权方式。

HALCON 为 MVTec 的商业软件；使用本项目需要自行取得合法的 HALCON 安装与许可。
