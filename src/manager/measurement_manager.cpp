#include "measurement_manager.h"
#include "measure/measurement_calculator_registry.h"

namespace manager {

void MeasurementManager::clear() {
    items_.clear();
}

bool MeasurementManager::removeItem(const std::string& measurementId) {
    for (auto it = items_.begin(); it != items_.end(); ++it) {
        if (it->measurementId == measurementId) {
            items_.erase(it);
            return true;
        }
    }
    return false;
}

bool MeasurementManager::updateItem(const domain::MeasurementItem& item) {
    for (auto& existing : items_) {
        if (existing.measurementId == item.measurementId) {
            existing = item;
            return true;
        }
    }
    return false;
}

domain::MeasurementResult MeasurementManager::run(const domain::MeasurementItem& item,
                                                  const FeatureManager& features) const {
    return measure::MeasurementCalculatorRegistry::calculate(item, features);
}

std::vector<domain::MeasurementResult> MeasurementManager::runAll(const FeatureManager& features) const {
    std::vector<domain::MeasurementResult> results;
    results.reserve(items_.size());
    for (const auto& item : items_) {
        if (item.enabled) results.push_back(run(item, features));
    }
    return results;
}

} // namespace manager
