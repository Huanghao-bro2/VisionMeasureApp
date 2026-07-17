// ============================================================================
// line_measure_tool_test.cpp —— LineMeasureTool 测试（设计文档 §7 tests / §12）
//
// 说明：LineMeasureTool::run() 是集成路径，依赖 HALCON 运行时、ImageManager
// 持有的当前 HImage 以及一张带直边的夹具图像，属于集成/端到端测试范畴。
// 本文件覆盖“不依赖 HALCON”的可单元测试部分（构造、元数据、参数存取），
// 并为 run() 保留带 SKIP 标记的集成测试骨架，避免伪造“通过”。
//
// 独立编译（仅元数据部分）：
//   cl /std:c++17 /EHsc /I ..\src line_measure_tool_test.cpp \
//      ..\src\tools\line_measure_tool.cpp ..\src\halcon\halcon_exception_util.cpp \
//      /I <HALCON_INC> ... 需链接 HALCON 库
// ============================================================================
#include "tools/line_measure_tool.h"
#include "tools/tool_context.h"
#include "domain/line_tool_types.h"
#include "common/constants.h"
#include <cstdio>

using tools::LineMeasureTool;
using namespace domain;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_fail;
}

int main() {
    LineToolParams params;
    params.caliperCount = 24;
    params.threshold    = 35.0;

    LineMeasureTool tool("LineTool_001", "上边缘", "Line_001", params);

    // ---- 不依赖 HALCON 的元数据 / 参数存取 ----
    check(tool.id() == "LineTool_001", "id()");
    check(tool.name() == "上边缘", "name()");
    check(tool.outputFeatureId() == "Line_001", "outputFeatureId()");
    check(tool.params().caliperCount == 24, "params().caliperCount");
    check(tool.enabled(), "enabled() default true");

    tool.setEnabled(false);
    check(!tool.enabled(), "setEnabled(false)");

    tool.setName("下边缘");
    check(tool.name() == "下边缘", "setName()");

    LineToolParams p2 = params;
    p2.caliperCount = 30;
    tool.setParams(p2);
    check(tool.params().caliperCount == 30, "setParams()");

    // ---- 集成路径（需 HALCON + 夹具图像），当前跳过 ----
    // 完整测试应：ImageManager 载入含直边的图像 -> 构造 ToolContext ->
    // tool.run(ctx) 期望 true，且 lastResult().success == true，fitError <= maxFitError。
    std::printf("[SKIP] run(): 需 HALCON 运行时 + 夹具图像的集成环境\n");

    std::printf(g_fail == 0 ? "ALL PASSED\n" : "%d CHECK(S) FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
