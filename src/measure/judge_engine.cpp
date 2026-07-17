#include "judge_engine.h"
#include "common/constants.h"

namespace measure {

void JudgeEngine::judge(const domain::MeasurementItem& item, domain::MeasurementResult& result) {
    // 拷贝标准值/公差到结果，便于结果表直接展示
    result.nominalValue   = item.nominalValue;
    result.lowerTolerance = item.lowerTolerance;
    result.upperTolerance = item.upperTolerance;
    result.unit           = item.unit;

    // 计算上下限与误差
    result.lowerLimit = item.nominalValue + item.lowerTolerance;
    result.upperLimit = item.nominalValue + item.upperTolerance;
    result.error      = result.value - item.nominalValue;

    // 判定 OK / NG
    if (result.value >= result.lowerLimit && result.value <= result.upperLimit) {
        result.status = constants::judge_status::OK;
    } else {
        result.status = constants::judge_status::NG;
    }
}

} // namespace measure
