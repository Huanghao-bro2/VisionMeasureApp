#pragma once
#include "domain/geometry_types.h"

// ============================================================================
// geometry_calculator.h —— 纯几何计算（设计文档 15）
// 不依赖 Qt，不依赖 HALCON。所有函数为静态无状态计算，便于单元测试。
// V0.1 实现基础函数，后续按需扩展（线线距离、圆心距、夹角等）。
// ============================================================================
namespace measure {

class GeometryCalculator {
public:
    // 两点欧氏距离
    static double distance(const domain::Point2D& p1, const domain::Point2D& p2);

    // 点到直线距离：|a*col + b*row + c|（要求 a,b 已归一化 a^2+b^2=1）
    static double pointToLineDistance(const domain::Point2D& p, const domain::Line2D& line);

    // 线线距离：取 line1 中点到 line2 的垂距（对近平行线稳健）
    static double lineToLineDistance(const domain::Line2D& line1, const domain::Line2D& line2);

    // 两直线夹角（弧度，范围 [0, pi/2]）
    static double lineAngle(const domain::Line2D& line1, const domain::Line2D& line2);

    // 圆心距
    static double circleCenterDistance(const domain::Circle2D& c1, const domain::Circle2D& c2);

    // 线到圆心距离
    static double lineToCircleCenterDistance(const domain::Line2D& line, const domain::Circle2D& circle);

    // 圆半径 / 直径
    static double circleRadius(const domain::Circle2D& circle);
    static double circleDiameter(const domain::Circle2D& circle);
};

} // namespace measure
