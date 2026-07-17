#pragma once
#include <string>
#include <vector>
#include "common/constants.h"

// ============================================================================
// measurement_types.h —— 测量项与测量结果（设计文档 9.11 / 9.12）
// V0.1 先定义结构，V0.2 做线线距离时正式使用。
// ============================================================================
namespace domain {

// 9.11 测量项：只声明依赖的几何特征与公差，不直接处理图像
struct MeasurementItem {
    std::string measurementId;
    std::string measurementName;
    std::string measurementType;               // 见 constants::measure_type
    std::vector<std::string> inputFeatureIds;   // 依赖的特征 ID，如 {"Line_001","Line_002"}
    double      nominalValue   = 0.0;
    double      upperTolerance = 0.0;
    double      lowerTolerance = 0.0;
    std::string unit           = constants::unit::Px;
    bool        enabled        = true;
};

// 9.12 测量结果
struct MeasurementResult {
    std::string measurementId;
    std::string measurementName;
    std::string measurementType;
    double      value          = 0.0;
    double      nominalValue    = 0.0;
    double      lowerTolerance   = 0.0;
    double      upperTolerance   = 0.0;
    double      lowerLimit       = 0.0;
    double      upperLimit       = 0.0;
    double      error            = 0.0;
    std::string unit             = constants::unit::Px;
    std::string status           = constants::judge_status::Invalid; // OK/NG/Invalid/NotRun
    std::string message;
};

} // namespace domain
