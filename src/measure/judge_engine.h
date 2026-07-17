#pragma once
#include "domain/measurement_types.h"

// ============================================================================
// judge_engine.h —— OK/NG 公差判定（设计文档 16）
// 不依赖 Qt / HALCON。V0.1 定义并可用，V0.2 起在测量流程正式启用。
// 判定逻辑：
//   lowerLimit = nominalValue + lowerTolerance
//   upperLimit = nominalValue + upperTolerance
//   error      = value - nominalValue
//   lowerLimit <= value <= upperLimit -> OK，否则 NG
// ============================================================================
namespace measure {

class JudgeEngine {
public:
    // 根据测量项的标准值/公差，填充 result 的 limit/error/status 字段。
    // 传入的 result.value 应已由 MeasurementManager 计算好。
    static void judge(const domain::MeasurementItem& item, domain::MeasurementResult& result);
};

} // namespace measure
