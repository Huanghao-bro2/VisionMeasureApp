#include "geometry_calculator.h"
#include <cmath>

namespace measure {

// MSVC 默认不定义 M_PI，使用本地常量避免依赖 _USE_MATH_DEFINES
static constexpr double kPi = 3.14159265358979323846;

using domain::Point2D;
using domain::Line2D;
using domain::Circle2D;

double GeometryCalculator::distance(const Point2D& p1, const Point2D& p2) {
    const double dr = p1.row - p2.row;
    const double dc = p1.col - p2.col;
    return std::sqrt(dr * dr + dc * dc);
}

double GeometryCalculator::pointToLineDistance(const Point2D& p, const Line2D& line) {
    // 直线一般式 a*col + b*row + c = 0，a^2+b^2 应为 1。
    // 若未归一化则在此处归一化，保证结果为真实几何距离。
    const double norm = std::sqrt(line.a * line.a + line.b * line.b);
    if (norm < 1e-12)
        return 0.0;
    return std::fabs(line.a * p.col + line.b * p.row + line.c) / norm;
}

double GeometryCalculator::lineToLineDistance(const Line2D& line1, const Line2D& line2) {
    // 取 line1 中点，求到 line2 的垂距。适用于近平行线（如螺丝两端面）。
    Point2D mid;
    mid.row = (line1.startPoint.row + line1.endPoint.row) * 0.5;
    mid.col = (line1.startPoint.col + line1.endPoint.col) * 0.5;
    return pointToLineDistance(mid, line2);
}

double GeometryCalculator::lineAngle(const Line2D& line1, const Line2D& line2) {
    // 用方向向量夹角，结果规约到 [0, pi/2]
    double a1 = line1.angleRad;
    double a2 = line2.angleRad;
    double diff = std::fabs(a1 - a2);
    while (diff > kPi) diff -= kPi;      // 直线无方向，周期 pi
    if (diff > kPi / 2.0) diff = kPi - diff;
    return diff;
}

double GeometryCalculator::circleCenterDistance(const Circle2D& c1, const Circle2D& c2) {
    return distance(c1.center, c2.center);
}

double GeometryCalculator::lineToCircleCenterDistance(const Line2D& line, const Circle2D& circle) {
    return pointToLineDistance(circle.center, line);
}

double GeometryCalculator::circleRadius(const Circle2D& circle) {
    return circle.radius;
}

double GeometryCalculator::circleDiameter(const Circle2D& circle) {
    return circle.radius * 2.0;
}

} // namespace measure
