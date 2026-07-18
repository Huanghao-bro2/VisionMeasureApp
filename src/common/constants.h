#pragma once
#include <string>

// ============================================================================
// constants.h —— 集中定义类型字符串常量，避免裸字符串拼写错误（设计文档 附录 A）
// 工具类型 / 边缘极性 / 边缘选择 / 测量类型 / 判定状态
// ============================================================================
namespace constants {

// 工具类型（对应 ToolConfig.toolType）
namespace tool_type {
    inline constexpr const char* LineMeasure    = "LineMeasureTool";
    inline constexpr const char* CircleMeasure   = "CircleMeasureTool";    // 后续
    inline constexpr const char* EdgePairMeasure = "EdgePairMeasureTool";  // 后续
    inline constexpr const char* TemplateMatch = "TemplateMatchTool";
}

// 边缘极性 transition（measure_pos 的 Transition 参数）
namespace transition {
    inline constexpr const char* Positive = "positive";
    inline constexpr const char* Negative = "negative";
    inline constexpr const char* All      = "all";
}

// 边缘选择方式 select（measure_pos 的 Select 参数）
namespace edge_select {
    inline constexpr const char* First     = "first";
    inline constexpr const char* Last      = "last";
    inline constexpr const char* Strongest = "strongest";
    inline constexpr const char* All       = "all";
}

// 测量类型（对应 MeasurementItem.measurementType）
namespace measure_type {
    inline constexpr const char* LineLineDistance   = "LineLineDistance";
    inline constexpr const char* LineAngle          = "LineAngle";
    inline constexpr const char* CircleRadius       = "CircleRadius";
    inline constexpr const char* CircleDiameter     = "CircleDiameter";
    inline constexpr const char* CircleCenterDist   = "CircleCenterDistance";   // V0.4 圆心到圆心
    inline constexpr const char* LineToCircleCenter = "LineToCircleCenter";     // V0.4 线到圆心
    inline constexpr const char* EdgePairDistance   = "EdgePairDistance";       // V0.5 一对边距离
}

// 判定状态（对应 MeasurementResult.status）
namespace judge_status {
    inline constexpr const char* OK      = "OK";
    inline constexpr const char* NG      = "NG";
    inline constexpr const char* Invalid = "Invalid";
    inline constexpr const char* NotRun  = "NotRun";
}

// 单位
namespace unit {
    inline constexpr const char* Px = "px";
    inline constexpr const char* Mm = "mm";
    inline constexpr const char* Deg = "°";   // 角度测量单位
}

} // namespace constants
