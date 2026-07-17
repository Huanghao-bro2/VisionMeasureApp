#pragma once
#include <string>
#include <vector>
#include "geometry_types.h"
#include "common/constants.h"

// ============================================================================
// circle_tool_types.h —— 找圆工具参数与结果（设计文档 §22 V0.3）
// 找圆采用环形径向卡尺：以标称圆(圆心+半径)为基准，沿圆周均布 N 个径向卡尺，
// measure_pos 提取边缘点，fit_circle_contour_xld 拟合圆。参数风格与找直线一致。
// ============================================================================
namespace domain {

// 圆 ROI：圆心 + 标称半径（HALCON draw_circle 交互结果）
struct CircleRoiData {
    double centerRow = 0.0;
    double centerCol = 0.0;
    double radius    = 50.0;
    bool   isValid   = false;
};

// 找圆工具参数
struct CircleToolParams {
    CircleRoiData roi;                                       // 环形基准
    int         caliperCount     = 50;                       // 圆周上均布卡尺数量
    double      caliperLength    = 10.0;                     // 卡尺径向搜索长度
    double      caliperWidth     = 10.0;                     // 卡尺切向宽度
    double      sigma            = 1.0;                      // 边缘平滑参数
    double      threshold        = 15.0;                     // 边缘幅值阈值
    std::string transition       = constants::transition::All;       // positive/negative/all
    std::string select           = constants::edge_select::Strongest;// first/last/strongest/all
    double      maxFitError       = 10.0;                    // 最大拟合误差
    int         minEdgePointCount = 10;                      // 最少有效边缘点数量
};

// 找圆工具结果
struct CircleToolResult {
    bool                 success = false;
    std::vector<Point2D> edgePoints;   // 提取到的边缘点
    Circle2D             fittedCircle; // 拟合圆
    std::string          message;      // 结果/失败原因
};

} // namespace domain
