#pragma once
#include <string>
#include <vector>
#include "tool_config_types.h"
#include "measurement_types.h"
#include "common/constants.h"

// ============================================================================
// project_types.h —— 项目配置（设计文档 9.13）
// 一个项目 = 一个型号 = 一套完整检测方案，参数与其他项目完全隔离。
// ============================================================================
namespace domain {

struct ProjectConfig {
    std::string projectId;
    std::string projectName;
    std::string projectType;
    std::string materialCode;
    std::string description;
    std::string unit    = constants::unit::Px;
    std::string version = "1.0.0";
    std::vector<ToolConfig>      toolConfigs;
    std::vector<MeasurementItem> measurementItems;
};

} // namespace domain
