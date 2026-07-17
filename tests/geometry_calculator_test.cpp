// ============================================================================
// geometry_calculator_test.cpp —— GeometryCalculator 单元测试（设计文档 §7 tests）
// 纯几何计算，不依赖 Qt / HALCON，可独立编译运行：
//   cl /std:c++17 /EHsc /I ..\src geometry_calculator_test.cpp ..\src\measure\geometry_calculator.cpp
// ============================================================================
#include "measure/geometry_calculator.h"
#include "domain/geometry_types.h"
#include <cmath>
#include <cstdio>

using measure::GeometryCalculator;
using namespace domain;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_fail;
}
static bool nearEq(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

int main() {
    // distance：点以 (row,col) 表示，(0,0)->(3,4) 欧氏距离应为 5
    {
        Point2D p1{0.0, 0.0};
        Point2D p2{3.0, 4.0};
        check(nearEq(GeometryCalculator::distance(p1, p2), 5.0), "distance((0,0),(3,4))==5");
    }

    // circleRadius / circleDiameter
    {
        Circle2D c;
        c.radius = 12.5;
        check(nearEq(GeometryCalculator::circleRadius(c), 12.5), "circleRadius==12.5");
        check(nearEq(GeometryCalculator::circleDiameter(c), 25.0), "circleDiameter==25.0");
    }

    // circleCenterDistance：两圆心 (0,0) 与 (0,10) 距离 10
    {
        Circle2D a, b;
        a.center = {0.0, 0.0};
        b.center = {0.0, 10.0};
        check(nearEq(GeometryCalculator::circleCenterDistance(a, b), 10.0), "circleCenterDistance==10");
    }

    // pointToLineDistance：直线 col=0 归一化为 a=1,b=0,c=0，点 (row=5,col=3) 垂距为 3
    {
        Line2D line;
        line.a = 1.0; line.b = 0.0; line.c = 0.0;
        Point2D p{5.0, 3.0};
        check(nearEq(GeometryCalculator::pointToLineDistance(p, line), 3.0), "pointToLineDistance==3");
    }

    std::printf(g_fail == 0 ? "ALL PASSED\n" : "%d CHECK(S) FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
