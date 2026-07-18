#pragma once
#include <string>

// ============================================================================
// app_config.h —— 应用级常量配置
// ============================================================================
namespace app {

namespace config {
    inline constexpr const char* AppName    = "VisionMeasureApp";
    inline constexpr const char* AppVersion = "0.5.0";
    inline constexpr const char* ProjectFileName = "project.json";

    // 项目子目录名
    inline constexpr const char* DirImages  = "images";
    inline constexpr const char* DirLogs    = "logs";
    inline constexpr const char* DirResults = "results";
    inline constexpr const char* DirModels  = "models";
}

} // namespace app
