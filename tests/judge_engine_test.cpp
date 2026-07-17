// ============================================================================
// judge_engine_test.cpp —— JudgeEngine OK/NG 判定单元测试（设计文档 §7 tests / §16）
// 纯逻辑，不依赖 Qt / HALCON，可独立编译运行：
//   cl /std:c++17 /EHsc /I ..\src judge_engine_test.cpp ..\src\measure\judge_engine.cpp
// 判定规则：lowerLimit=nominal+lowerTol, upperLimit=nominal+upperTol,
//          error=value-nominal, lowerLimit<=value<=upperLimit -> OK 否则 NG
// ============================================================================
#include "measure/judge_engine.h"
#include "domain/measurement_types.h"
#include "common/constants.h"
#include <cmath>
#include <cstdio>

using measure::JudgeEngine;
using namespace domain;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_fail;
}
static bool nearEq(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

static MeasurementItem makeItem() {
    MeasurementItem item;
    item.measurementId   = "Measure_001";
    item.measurementName = "长度";
    item.nominalValue    = 10.0;
    item.lowerTolerance  = -0.5;
    item.upperTolerance  = 0.5;
    return item;
}

int main() {
    const MeasurementItem item = makeItem();

    // 落在公差带内 -> OK，limit/error 正确
    {
        MeasurementResult r;
        r.value = 10.2;
        JudgeEngine::judge(item, r);
        check(nearEq(r.lowerLimit, 9.5), "lowerLimit==9.5");
        check(nearEq(r.upperLimit, 10.5), "upperLimit==10.5");
        check(nearEq(r.error, 0.2), "error==0.2");
        check(r.status == constants::judge_status::OK, "status OK when in tolerance");
    }

    // 超上限 -> NG
    {
        MeasurementResult r;
        r.value = 10.8;
        JudgeEngine::judge(item, r);
        check(r.status == constants::judge_status::NG, "status NG when above upper limit");
    }

    // 低于下限 -> NG
    {
        MeasurementResult r;
        r.value = 9.2;
        JudgeEngine::judge(item, r);
        check(r.status == constants::judge_status::NG, "status NG when below lower limit");
    }

    std::printf(g_fail == 0 ? "ALL PASSED\n" : "%d CHECK(S) FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
