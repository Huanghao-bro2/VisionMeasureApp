cmake_minimum_required(VERSION 3.20)

# ============================================================================
# VisionMeasureApp - 工业尺寸测量上位机 V0.1
# 技术路线：C++17 + Qt6(msvc2022_64) + HALCON 25.11 + CMake
# 注意：HALCON C++ 接口为 MSVC 编译，必须使用 MSVC 工具链（不可用 MinGW）。
# ============================================================================

project(VisionMeasureApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Qt 自动处理 moc / rcc / uic
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 让 cmake 目录里的自定义查找脚本可用
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ---------------------------------------------------------------------------
# Qt6：默认指向本机安装路径，可用 -DCMAKE_PREFIX_PATH=... 覆盖
# ---------------------------------------------------------------------------
if(NOT DEFINED CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "D:/QT/6.10.2/msvc2022_64")
endif()

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Concurrent)

# ---------------------------------------------------------------------------
# HALCON：由 cmake/FindHALCON.cmake 定位头文件与库
# ---------------------------------------------------------------------------
find_package(HALCON REQUIRED)

# ---------------------------------------------------------------------------
# 源码收集
# ---------------------------------------------------------------------------
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

# Qt 资源（全局 qss 等）；AUTORCC 已开启，加入源即可编译进程序
set(APP_RESOURCES "${CMAKE_CURRENT_SOURCE_DIR}/resources/resources.qrc")

qt_add_executable(VisionMeasureApp WIN32 ${APP_SOURCES} ${APP_RESOURCES})
# 显式列出新增参数面板，确保 CMake 重新生成时 MSVC 工程包含其实现文件。
target_sources(VisionMeasureApp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/template_match_tool_param_panel.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/template_match_tool_param_panel.h"
)

target_include_directories(VisionMeasureApp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    ${HALCON_INCLUDE_DIRS}
)

target_link_libraries(VisionMeasureApp PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Concurrent
    ${HALCON_LIBS}
)

# HALCON 运行期 DLL 目录（供 windeployqt 之外的运行时查找）
if(DEFINED HALCON_BIN_DIR)
    set_target_properties(VisionMeasureApp PROPERTIES
        VS_DEBUGGER_ENVIRONMENT "PATH=${HALCON_BIN_DIR};%PATH%")
endif()

# ---------------------------------------------------------------------------
# 构建后：部署 Qt 运行时（windeployqt）
# ---------------------------------------------------------------------------
find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${CMAKE_PREFIX_PATH}/bin")
if(WINDEPLOYQT_EXECUTABLE)
    add_custom_command(TARGET VisionMeasureApp POST_BUILD
        COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations "$<TARGET_FILE:VisionMeasureApp>"
        COMMENT "部署 Qt 运行时依赖 (windeployqt)")
endif()

# ---------------------------------------------------------------------------
# 单元测试（设计文档 §7 tests/ / §20 测试要求）
# 用 `ctest` 或 `cmake --build . --target <name>` 运行；可用 -DBUILD_TESTING=OFF 关闭。
# ---------------------------------------------------------------------------
option(BUILD_TESTING "构建单元测试" ON)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
