#include "tool_execution_service.h"
#include "tool_manager.h"
#include "measurement_manager.h"
#include "feature_manager.h"
#include "common/app_logger.h"
#include <exception>

namespace manager {

ToolExecutionResult ToolExecutionService::execute(ToolManager& tools,
                                                   MeasurementManager& measurements,
                                                   FeatureManager& features,
                                                   tools::ToolContext& context,
                                                   const std::atomic_bool& cancelRequested) const {
    ToolExecutionResult result;
    try {
    features.clear(); // 重跑前清除旧特征，避免脏数据参与测量。

    for (const auto& tool : tools.all()) {
        if (cancelRequested.load()) { result.cancelled = true; break; }
        if (!tool->enabled()) continue;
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
