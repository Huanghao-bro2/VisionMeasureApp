#pragma once
#include <cmath>
#include "roi_data.h"
#include "circle_tool_types.h"
#include "tools/tool_context.h"

namespace domain {

inline void transformPoint(double& row, double& col, const tools::RoiTransform& transform) {
    if (!transform.valid) return;
    const double dr = row - transform.referenceRow;
    const double dc = col - transform.referenceCol;
    const double s = std::sin(transform.angle);
    const double c = std::cos(transform.angle);
    // 与 HALCON rectangle2 的 phi 使用同一旋转约定：
    // P' = Target + R(angle) * (P - Reference)。
    row = transform.targetRow + c * dr - s * dc;
    col = transform.targetCol + s * dr + c * dc;
}

inline RoiData transformedRoi(RoiData roi, const tools::RoiTransform& transform) {
    transformPoint(roi.centerRow, roi.centerCol, transform);
    if (transform.valid) roi.phi += transform.angle;
    return roi;
}

inline CircleRoiData transformedRoi(CircleRoiData roi, const tools::RoiTransform& transform) {
    transformPoint(roi.centerRow, roi.centerCol, transform);
    return roi;
}

} // namespace domain
