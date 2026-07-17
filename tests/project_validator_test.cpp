#include "manager/project_validator.h"
#include "common/constants.h"
#include <cstdio>

namespace {
int failures = 0;
void check(bool condition, const char* description) {
    std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", description);
    if (!condition) ++failures;
}

domain::ToolConfig lineTool(const std::string& id, const std::string& feature) {
    domain::ToolConfig tool;
    tool.toolId = id;
    tool.toolName = "找直线";
    tool.toolType = constants::tool_type::LineMeasure;
    tool.outputFeatureId = feature;
    return tool;
}

domain::MeasurementItem distanceMeasure(const std::string& id,
                                        const std::string& first,
                                        const std::string& second) {
    domain::MeasurementItem measure;
    measure.measurementId = id;
    measure.measurementName = "线线距离";
    measure.measurementType = constants::measure_type::LineLineDistance;
    measure.inputFeatureIds = {first, second};
    measure.lowerTolerance = -1.0;
    measure.upperTolerance = 1.0;
    return measure;
}
}

int main() {
    domain::ProjectConfig valid;
    valid.projectName = "Valid";
    valid.toolConfigs = {lineTool("LineTool_001", "Line_001"),
                         lineTool("LineTool_002", "Line_002")};
    valid.measurementItems = {distanceMeasure("Measure_001", "Line_001", "Line_002")};
    check(manager::ProjectValidator::validate(valid).isEmpty(), "valid project passes validation");

    domain::ProjectConfig invalid = valid;
    invalid.toolConfigs.push_back(lineTool("LineTool_001", "Line_001"));
    invalid.measurementItems[0].inputFeatureIds[1] = "Missing_Line";
    invalid.measurementItems[0].lowerTolerance = 2.0;
    invalid.measurementItems[0].upperTolerance = 1.0;
    const QStringList issues = manager::ProjectValidator::validate(invalid);
    check(issues.size() >= 3, "duplicate IDs, missing feature and invalid tolerance are reported");

    domain::ProjectConfig wrongType = valid;
    wrongType.toolConfigs[1] = lineTool("CircleTool_001", "Circle_001");
    wrongType.toolConfigs[1].toolType = constants::tool_type::CircleMeasure;
    const QStringList typeIssues = manager::ProjectValidator::validate(wrongType);
    check(!typeIssues.isEmpty(), "feature type incompatible with measurement is reported");

    std::printf(failures == 0 ? "ALL PASSED\n" : "%d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
