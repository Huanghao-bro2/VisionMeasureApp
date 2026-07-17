#pragma once
#include <string>
#include <vector>
#include "geometry_types.h"
#include "roi_data.h"
#include "common/constants.h"

// ============================================================================
// line_tool_types.h —— 找直线工具参数与结果（设计文档 9.8 / 9.9）
// ============================================================================
namespace domain {

// 9.8 找直线工具参数
struct LineToolParams {
    RoiData     roi;                                     // 工具 ROI
    int         caliperCount    = 50;                    // 卡尺数量
    double      caliperLength   = 10.0;                  // 卡尺搜索长度
    double      caliperWidth    = 10.0;                  // 卡尺宽度
    double      sigma           = 1.0;                   // 边缘平滑参数
    double      threshold       = 15.0;                  // 边缘幅值阈值
    std::string transition      = constants::transition::All;      // positive/negative/all
    std::string select          = constants::edge_select::Strongest; // first/last/strongest/all
    double      maxFitError      = 10.0;                 // 最大拟合误差
    int         minEdgePointCount = 10;                  // 最少有效边缘点数量
};

// 9.9 找直线工具结果
struct LineToolResult {
    bool                 success = false;
    std::vector<Point2D> edgePoints;   // 提取到的边缘点
    Line2D               fittedLine;   // 拟合直线
    std::string          message;      // 结果/失败原因
};

} // namespace domain
