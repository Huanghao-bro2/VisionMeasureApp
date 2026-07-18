#include "tool_execution_service.h"
#include "tool_manager.h"
#include "measurement_manager.h"
#include "feature_manager.h"
#include "tools/template_match_tool.h"
#include "common/app_logger.h"
#include "common/constants.h"
#include <exception>
#include <vector>

namespace manager {

ToolExecutionResult ToolExecutionService::execute(ToolManager& tools,
                                                   MeasurementManager& measurements,
                                                   FeatureManager& features,
                                                   tools::ToolContext& context,
                                                   const std::atomic_bool& cancelRequested) const {
    ToolExecutionResult result;
    try {
    features.clear(); // 重跑前清除旧特征，避免脏数据参与测量。

    // 定位模板是其他工具可选的坐标基准，必须先完成；不依赖用户在树中的添加顺序。
    std::vector<tools::IVisionTool*> runOrder;
    runOrder.reserve(tools.count());
    for (const auto& tool : tools.all()) {
        if (tool->type() == constants::tool_type::TemplateMatch)
            runOrder.push_back(tool.get());
    }
    for (const auto& tool : tools.all()) {
        if (tool->type() != constants::tool_type::TemplateMatch)
            runOrder.push_back(tool.get());
    }

    for (auto* tool : runOrder) {
        if (cancelRequested.load()) { result.cancelled = true; break; }
        if (!tool->enabled()) continue;
        context.roiTransform = {};
        if (!tool->referenceToolId().empty()) {
            const auto* reference = dynamic_cast<const tools::TemplateMatchTool*>(
                tools.tool(tool->referenceToolId()));
            if (!reference || !reference->lastResult().success) {
                ++result.toolRunCount;
                const std::string error = "基准模板未成功定位或未排在当前工具之前";
                result.toolErrors.push_back(tool->id() + ": " + error);
                LOG_WARN("流程中跳过工具：" + tool->id() + " - " + error);
                continue;
            }
            const auto& taught = reference->params().roi;
            const auto& pose = reference->lastResult();
            context.roiTransform = {true, taught.centerRow, taught.centerCol,
                                    pose.row, pose.col, pose.angle};
        }
        ++result.toolRunCount;
        if (tool->run(context)) {
            ++result.toolOkCount;
        } else {
            result.toolErrors.push_back(tool->id() + ": " + tool->lastError());
            LOG_WARN("流程中工具运行失败：" + tool->id() + " - " + tool->lastError());
        }
    }
    result.toolsAllOk = !result.cancelled && result.toolRunCount > 0 && result.toolOkCount == result.toolRunCount;
    if (!result.cancelled) result.measurements = measurements.runAll(features);
    } catch (const std::exception& e) {
        result.fatalError = e.what();
        LOG_ERROR("流程执行异常：" + result.fatalError);
    } catch (...) {
        result.fatalError = "未知异常";
        LOG_ERROR("流程执行发生未知异常");
    }
    LOG_INFO("流程执行完成：工具 " + std::to_string(result.toolOkCount) + "/" +
             std::to_string(result.toolRunCount) + " 成功，测量项 " +
             std::to_string(result.measurements.size()) + " 个");
    return result;
}

} // namespace manager
