#include "measurement_calculator_registry.h"
#include "geometry_calculator.h"
#include "judge_engine.h"
#include "manager/feature_manager.h"
#include "common/constants.h"
#include <memory>
#include <vector>

namespace measure {
namespace {

domain::MeasurementResult baseResult(const domain::MeasurementItem& item) {
    domain::MeasurementResult result;
    result.measurementId = item.measurementId;
    result.measurementName = item.measurementName;
    result.measurementType = item.measurementType;
    result.unit = item.unit;
    return result;
}

class LineCalculator final : public IMeasurementCalculator {
public:
    bool supports(const domain::MeasurementItem& item) const override {
        return item.measurementType == constants::measure_type::LineLineDistance ||
               item.measurementType == constants::measure_type::LineAngle;
    }
    domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                        const manager::FeatureManager& features) const override {
        auto result = baseResult(item);
        if (item.inputFeatureIds.size() < 2) {
            result.status = constants::judge_status::Invalid;
            result.message = item.measurementType == constants::measure_type::LineAngle
                ? "两线夹角需要 2 个直线特征" : "线线距离需要 2 个直线特征";
            return result;
        }
        bool first = false, second = false;
        const auto line1 = features.getLine(item.inputFeatureIds[0], &first);
        const auto line2 = features.getLine(item.inputFeatureIds[1], &second);
        if (!first || !second) {
            result.status = constants::judge_status::Invalid;
            result.message = item.measurementType == constants::measure_type::LineAngle
                ? "缺少输入特征"
                : "缺少输入特征：" + item.inputFeatureIds[0] + " / " + item.inputFeatureIds[1];
            return result;
        }
        result.value = item.measurementType == constants::measure_type::LineAngle
            ? GeometryCalculator::lineAngle(line1, line2) * (180.0 / 3.14159265358979323846)
            : GeometryCalculator::lineToLineDistance(line1, line2);
        JudgeEngine::judge(item, result);
        return result;
    }
};

class CircleCalculator final : public IMeasurementCalculator {
public:
    bool supports(const domain::MeasurementItem& item) const override {
        return item.measurementType == constants::measure_type::CircleRadius ||
               item.measurementType == constants::measure_type::CircleDiameter;
    }
    domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                        const manager::FeatureManager& features) const override {
        auto result = baseResult(item);
        if (item.inputFeatureIds.empty()) {
            result.status = constants::judge_status::Invalid;
            result.message = "圆半径/直径测量需要 1 个圆特征";
            return result;
        }
        bool found = false;
        const auto circle = features.getCircle(item.inputFeatureIds[0], &found);
        if (!found) {
            result.status = constants::judge_status::Invalid;
            result.message = "缺少输入特征：" + item.inputFeatureIds[0];
            return result;
        }
        result.value = item.measurementType == constants::measure_type::CircleRadius
            ? GeometryCalculator::circleRadius(circle) : GeometryCalculator::circleDiameter(circle);
        JudgeEngine::judge(item, result);
        return result;
    }
};

class DistanceCalculator final : public IMeasurementCalculator {
public:
    bool supports(const domain::MeasurementItem& item) const override {
        return item.measurementType == constants::measure_type::CircleCenterDist ||
               item.measurementType == constants::measure_type::LineToCircleCenter;
    }
    domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                        const manager::FeatureManager& features) const override {
        auto result = baseResult(item);
        if (item.inputFeatureIds.size() < 2) {
            result.status = constants::judge_status::Invalid;
            result.message = item.measurementType == constants::measure_type::CircleCenterDist
                ? "圆心距需要 2 个圆特征" : "线到圆心距离需要 1 个直线特征与 1 个圆特征";
            return result;
        }
        if (item.measurementType == constants::measure_type::CircleCenterDist) {
            bool first = false, second = false;
            const auto c1 = features.getCircle(item.inputFeatureIds[0], &first);
            const auto c2 = features.getCircle(item.inputFeatureIds[1], &second);
            if (!first || !second) {
                result.status = constants::judge_status::Invalid;
                result.message = "缺少输入特征：" + item.inputFeatureIds[0] + " / " + item.inputFeatureIds[1];
                return result;
            }
            result.value = GeometryCalculator::circleCenterDistance(c1, c2);
        } else {
            bool lineFound = false, circleFound = false;
            const auto line = features.getLine(item.inputFeatureIds[0], &lineFound);
            const auto circle = features.getCircle(item.inputFeatureIds[1], &circleFound);
            if (!lineFound || !circleFound) {
                result.status = constants::judge_status::Invalid;
                result.message = "缺少输入特征：" + item.inputFeatureIds[0] + " / " + item.inputFeatureIds[1];
                return result;
            }
            result.value = GeometryCalculator::lineToCircleCenterDistance(line, circle);
        }
        JudgeEngine::judge(item, result);
        return result;
    }
};

class EdgePairCalculator final : public IMeasurementCalculator {
public:
    bool supports(const domain::MeasurementItem& item) const override {
        return item.measurementType == constants::measure_type::EdgePairDistance;
    }
    domain::MeasurementResult calculate(const domain::MeasurementItem& item,
                                        const manager::FeatureManager& features) const override {
        auto result = baseResult(item);
        if (item.inputFeatureIds.empty()) {
            result.status = constants::judge_status::Invalid;
            result.message = "一对边距离测量需要 1 个一对边特征";
            return result;
        }
        bool found = false;
        const auto edgePair = features.getEdgePair(item.inputFeatureIds[0], &found);
        if (!found) {
            result.status = constants::judge_status::Invalid;
            result.message = "缺少输入特征：" + item.inputFeatureIds[0];
            return result;
        }
        result.value = edgePair.distance;
        JudgeEngine::judge(item, result);
        return result;
    }
};

const std::vector<std::unique_ptr<IMeasurementCalculator>>& calculators() {
    static const std::vector<std::unique_ptr<IMeasurementCalculator>> instances = [] {
        std::vector<std::unique_ptr<IMeasurementCalculator>> values;
        values.emplace_back(std::make_unique<LineCalculator>());
        values.emplace_back(std::make_unique<CircleCalculator>());
        values.emplace_back(std::make_unique<DistanceCalculator>());
        values.emplace_back(std::make_unique<EdgePairCalculator>());
        return values;
    }();
    return instances;
}
} // namespace

domain::MeasurementResult MeasurementCalculatorRegistry::calculate(
    const domain::MeasurementItem& item, const manager::FeatureManager& features) {
    for (const auto& calculator : calculators()) {
        if (calculator->supports(item)) return calculator->calculate(item, features);
    }
    auto result = baseResult(item);
    result.status = constants::judge_status::NotRun;
    result.message = "暂不支持的测量类型：" + item.measurementType;
    return result;
}

} // namespace measure
