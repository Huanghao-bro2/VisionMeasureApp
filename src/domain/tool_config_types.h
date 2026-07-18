#pragma once
#include <string>
#include "line_tool_types.h"
#include "circle_tool_types.h"
#include "edge_pair_tool_types.h"
#include "template_match_tool_types.h"
#include "roi_data.h"

// ============================================================================
// tool_config_types.h —— 工具配置（设计文档 9.10，修订 FIX-1）
// 补齐 roi 与 params，使之与 project.json 中每个 tool_config 完全对应，
// 保证工具 ROI 与参数可持久化、可恢复。
// ============================================================================
namespace domain {

struct ToolConfig {
    std::string toolId;           // 如 LineTool_001
    std::string toolName;         // 如 "螺丝左端边缘"
    std::string toolType;         // 如 "LineMeasureTool"（见 constants::tool_type）
    bool        enabled = true;
    std::string outputFeatureId;  // 如 Line_001
    std::string referenceToolId;  // 可选模板基准工具 ID

    // FIX-1：ROI 与工具参数（V0.1 内置找直线参数）
    RoiData        roi;
    LineToolParams params;

    // V0.3 找圆工具参数（toolType == CircleMeasureTool 时使用；roi 内含圆心+半径）
    CircleToolParams circleParams;

    // V0.5 找一对边工具参数（toolType == EdgePairMeasureTool 时使用；roi 为旋转矩形）
    EdgePairToolParams edgePairParams;
    TemplateMatchToolParams templateMatchParams;

    // 后续异构工具（找圆等）的通用参数载荷，按 toolType 反序列化。V0.1 可为空。
    std::string    paramsJson;
};

} // namespace domain
