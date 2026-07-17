#pragma once
#include <atomic>
#include <string>
#include <vector>
#include "domain/measurement_types.h"
#include "tools/tool_context.h"

namespace manager {
class ToolManager;
class MeasurementManager;
class FeatureManager;

// 单次检测流程的纯执行结果，不包含任何 Qt/UI 对象。
struct ToolExecutionResult {
    bool cancelled = false;
    std::string fatalError;
    bool toolsAllOk = false;
    int toolOkCount = 0;
    int toolRunCount = 0;
    std::vector<std::string> toolErrors;
    std::vector<domain::MeasurementResult> measurements;
};

// 聚合“清空旧特征 → 运行工具 → 运行测量项”的完整执行职责。
class ToolExecutionService {
public:
    ToolExecutionResult execute(ToolManager& tools,
                                MeasurementManager& measurements,
                                FeatureManager& features,
                                tools::ToolContext& context,
                                const std::atomic_bool& cancelRequested) const;
};

} // namespace manager
