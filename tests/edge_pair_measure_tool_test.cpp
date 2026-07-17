// ============================================================================
// edge_pair_measure_tool_test.cpp —— EdgePairMeasureTool 测试（设计文档 §7 tests / §22 V0.5）
//
// 说明：EdgePairMeasureTool::run() 是集成路径，依赖 HALCON 运行时、ImageManager
// 持有的当前 HImage 以及一张带一对平行边的夹具图像，属于集成/端到端测试范畴。
// 本文件覆盖“不依赖 HALCON”的可单元测试部分（构造、元数据、类型、参数存取），
// 并为 run() 保留带 SKIP 标记的集成测试骨架，避免伪造“通过”。
// ============================================================================
#include "tools/edge_pair_measure_tool.h"
#include "tools/tool_context.h"
#include "domain/edge_pair_tool_types.h"
#include "common/constants.h"
#include <cstdio>

using tools::EdgePairMeasureTool;
using namespace domain;

static int g_fail = 0;
static void check(bool ok, const char* what) {
    std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++g_fail;
}

int main() {
    EdgePairToolParams params;
    params.caliperCount = 24;
    params.threshold    = 35.0;
    params.select       = constants::edge_select::All;

    EdgePairMeasureTool tool("EdgePairTool_001", "槽宽", "EdgePair_001", params);

    // ---- 不依赖 HALCON 的元数据 / 类型 / 参数存取 ----
    check(tool.id() == "EdgePairTool_001", "id()");
    check(tool.name() == "槽宽", "name()");
    check(tool.type() == constants::tool_type::EdgePairMeasure, "type()");
    check(tool.outputFeatureId() == "EdgePair_001", "outputFeatureId()");
    check(tool.params().caliperCount == 24, "params().caliperCount");
    check(tool.params().select == constants::edge_select::All, "params().select");

    tool.setName("间隙");
    check(tool.name() == "间隙", "setName()");

    EdgePairToolParams p2 = params;
    p2.caliperCount = 30;
    p2.threshold    = 40.0;
    tool.setParams(p2);
    check(tool.params().caliperCount == 30, "setParams().caliperCount");
    check(tool.params().threshold == 40.0, "setParams().threshold");

    // ---- 集成路径（需 HALCON + 夹具图像），当前跳过 ----
    // 完整测试应：ImageManager 载入含一对平行边的图像 -> 构造 ToolContext ->
    // tool.run(ctx) 期望 true，且 lastResult().success == true，两条边点数 >= minEdgePointCount，
    // result.distance 约等于夹具的已知边距。
    std::printf("[SKIP] run(): 需 HALCON 运行时 + 夹具图像的集成环境\n");

    std::printf(g_fail == 0 ? "ALL PASSED\n" : "%d CHECK(S) FAILED\n", g_fail);
    return g_fail == 0 ? 0 : 1;
}
