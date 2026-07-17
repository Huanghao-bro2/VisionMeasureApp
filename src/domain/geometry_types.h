#pragma once

// ============================================================================
// geometry_types.h —— 核心几何数据结构（设计文档 9.1~9.5）
// 约定：算法层统一使用 row/col（对应 HALCON 的 Row/Column），
//       避免与 Qt 的 x/y 混淆。
// ============================================================================
namespace domain {

// 9.1 二维点
struct Point2D {
    double row = 0.0;
    double col = 0.0;
};

// 9.2 二维直线
struct Line2D {
    Point2D startPoint;      // 用于显示的起点
    Point2D endPoint;        // 用于显示的终点
    double  angleRad = 0.0;  // 直线方向角（弧度）
    // 直线一般式：a * col + b * row + c = 0（约定 a^2 + b^2 = 1 归一化）
    double  a = 0.0;
    double  b = 0.0;
    double  c = 0.0;
    double  fitError = 0.0;  // 拟合误差，单位 px
};

// 9.3 二维圆
struct Circle2D {
    Point2D center;
    double  radius = 0.0;
    double  fitError = 0.0;
};

// 9.4 二维圆弧
struct Arc2D {
    Point2D center;
    double  radius = 0.0;
    double  startAngleRad = 0.0;
    double  endAngleRad = 0.0;
    double  arcAngleRad = 0.0;
};

// 9.5 一对边
struct EdgePair2D {
    Line2D line1;
    Line2D line2;
    double distance = 0.0;
    Line2D centerLine;
};

} // namespace domain
