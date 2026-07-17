#pragma once
#include "domain/measurement_types.h"

namespace manager { class FeatureManager; }

namespace measure {

// 测量算法统一契约：只读取几何特征，不依赖 UI、项目或 HALCON 图像。
class IMeasurementCalculator {
public:
    virtual ~IMeasurementCalculator() = default;
    virtual bool supports(const domain::MeasurementItem& item) const = 0;
    virtual domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                                const manager::FeatureManager& features) const = 0;
};

} // namespace measure
