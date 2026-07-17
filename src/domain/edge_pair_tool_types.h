#pragma once
#include <string>
#include <vector>
#include "geometry_types.h"
#include "roi_data.h"
#include "common/constants.h"

// ============================================================================
// edge_pair_tool_types.h —— 找一对边工具参数与结果（设计文档 §22 V0.5）
// 找一对边沿 ROI 主轴均布 N 个卡尺，measure_pairs 每卡尺提取第一对边缘：
//   N 个 first 点拟合 line1，N 个 second 点拟合 line2，两线距离即为一对边距离。
// 用于槽宽 / 间隙 / 引脚宽度等"一对平行边距离"测量。参数风格与找直线一致。
// ============================================================================
namespace domain {

// 找一对边工具参数（ROI 为旋转矩形，与找直线一致）
struct EdgePairToolParams {
    RoiData     roi;                                     // 工具 ROI
    int         caliperCount    = 50;                    // 卡尺数量
    double      caliperLength   = 10.0;                  // 卡尺搜索长度
    double      caliperWidth    = 10.0;                  // 卡尺宽度
    double      sigma           = 1.0;                   // 边缘平滑参数
    double      threshold       = 15.0;                  // 边缘幅值阈值
    std::string transition      = constants::transition::All;        // positive/negative/all
    std::string select          = constants::edge_select::All;       // all/first/last（成对选择）
    double      maxFitError      = 10.0;                 // 最大拟合误差
    int         minEdgePointCount = 10;                  // 每条边最少有效点数量
};

// 找一对边工具结果
struct EdgePairToolResult {
    bool                 success = false;
    std::vector<Point2D> edgePoints1;  // 第一条边的边缘点（各卡尺 first）
    std::vector<Point2D> edgePoints2;  // 第二条边的边缘点（各卡尺 second）
    EdgePair2D           result;       // line1 / line2 / distance / centerLine
    std::string          message;      // 结果/失败原因
};

} // namespace domain
