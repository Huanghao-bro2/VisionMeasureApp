#include "project_validator.h"
#include "common/constants.h"
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

namespace manager {

QStringList ProjectValidator::validate(const domain::ProjectConfig& config) {
    QStringList issues;
    std::unordered_set<std::string> toolIds, featureIds, measureIds;
    std::unordered_map<std::string, std::string> featureTypes;
    for (const auto& tool : config.toolConfigs) {
        if (tool.toolId.empty() || !toolIds.insert(tool.toolId).second)
            issues << QString("工具 ID 无效或重复：%1").arg(QString::fromStdString(tool.toolId));
        if (tool.outputFeatureId.empty() || !featureIds.insert(tool.outputFeatureId).second)
            issues << QString("输出特征 ID 无效或重复：%1").arg(QString::fromStdString(tool.outputFeatureId));
        else
            featureTypes.emplace(tool.outputFeatureId, tool.toolType);
        if (tool.toolType != constants::tool_type::LineMeasure &&
            tool.toolType != constants::tool_type::CircleMeasure &&
            tool.toolType != constants::tool_type::EdgePairMeasure &&
            tool.toolType != constants::tool_type::TemplateMatch)
            issues << QString("不支持的工具类型：%1").arg(QString::fromStdString(tool.toolType));
    }
    for (const auto& tool : config.toolConfigs) {
        if (tool.referenceToolId.empty()) continue;
        const auto target = std::find_if(config.toolConfigs.begin(), config.toolConfigs.end(),
            [&tool](const domain::ToolConfig& candidate) { return candidate.toolId == tool.referenceToolId; });
        if (tool.referenceToolId == tool.toolId || target == config.toolConfigs.end() ||
            target->toolType != constants::tool_type::TemplateMatch) {
            issues << QString("工具 %1 的模板绑定无效").arg(QString::fromStdString(tool.toolId));
        }
    }
    for (const auto& measure : config.measurementItems) {
        const QString id = QString::fromStdString(measure.measurementId);
        if (measure.measurementId.empty() || !measureIds.insert(measure.measurementId).second)
            issues << QString("测量项 ID 无效或重复：%1").arg(id);
        if (measure.measurementName.empty()) issues << QString("测量项名称为空：%1").arg(id);
        if (measure.lowerTolerance > measure.upperTolerance)
            issues << QString("测量项公差范围无效：%1").arg(id);
        const auto requireFeature = [&](size_t index, const char* expectedToolType) {
            if (measure.inputFeatureIds.size() <= index) return false;
            const auto it = featureTypes.find(measure.inputFeatureIds[index]);
            return it != featureTypes.end() && it->second == expectedToolType;
        };
        for (const auto& feature : measure.inputFeatureIds) {
            if (!featureIds.count(feature))
                issues << QString("测量项 %1 引用了不存在的特征：%2")
                              .arg(id, QString::fromStdString(feature));
        }
        const auto count = measure.inputFeatureIds.size();
        bool typeValid = true;
        if (measure.measurementType == constants::measure_type::LineLineDistance ||
            measure.measurementType == constants::measure_type::LineAngle) {
            typeValid = count == 2 && requireFeature(0, constants::tool_type::LineMeasure) &&
                        requireFeature(1, constants::tool_type::LineMeasure);
        } else if (measure.measurementType == constants::measure_type::CircleRadius ||
                   measure.measurementType == constants::measure_type::CircleDiameter) {
            typeValid = count == 1 && requireFeature(0, constants::tool_type::CircleMeasure);
        } else if (measure.measurementType == constants::measure_type::CircleCenterDist) {
            typeValid = count == 2 && requireFeature(0, constants::tool_type::CircleMeasure) &&
                        requireFeature(1, constants::tool_type::CircleMeasure);
        } else if (measure.measurementType == constants::measure_type::LineToCircleCenter) {
            typeValid = count == 2 && requireFeature(0, constants::tool_type::LineMeasure) &&
                        requireFeature(1, constants::tool_type::CircleMeasure);
        } else if (measure.measurementType == constants::measure_type::EdgePairDistance) {
            typeValid = count == 1 && requireFeature(0, constants::tool_type::EdgePairMeasure);
        } else {
            typeValid = false;
            issues << QString("不支持的测量类型：%1").arg(QString::fromStdString(measure.measurementType));
        }
        if (!typeValid)
            issues << QString("测量项 %1 的输入特征数量或类型不匹配").arg(id);
    }
    return issues;
}

} // namespace manager
