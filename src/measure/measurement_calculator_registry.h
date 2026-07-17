#pragma once
#include "i_measurement_calculator.h"

namespace measure {

class MeasurementCalculatorRegistry {
public:
    static domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                               const manager::FeatureManager& features);
};

} // namespace measure
