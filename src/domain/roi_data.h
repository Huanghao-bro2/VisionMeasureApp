#pragma once

// ============================================================================
// roi_data.h —— 旋转矩形 ROI（设计文档 9.6）
// 与 HALCON rectangle2 参数保持一致：
//   phi     单位为弧度
//   length1 主方向半长
//   length2 垂直方向半宽
// ============================================================================
namespace domain {

struct RoiData {
    double centerRow = 0.0;
    double centerCol = 0.0;
    double phi       = 0.0;    // 旋转角，弧度
    double length1   = 100.0;  // 主方向半长
    double length2   = 20.0;   // 垂直方向半宽
    bool   isValid   = false;
};

} // namespace domain
