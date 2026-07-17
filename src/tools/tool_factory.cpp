#include "tool_factory.h"
#include "line_measure_tool.h"
#include "circle_measure_tool.h"
#include "edge_pair_measure_tool.h"
#include "common/constants.h"

namespace tools {

std::unique_ptr<IVisionTool> ToolFactory::create(const domain::ToolConfig& config) {
    if (config.toolType == constants::tool_type::LineMeasure) {
        domain::LineToolParams params = config.params;
        params.roi = config.roi;
        return std::make_unique<LineMeasureTool>(config.toolId, config.toolName,
                                                 config.outputFeatureId, params, config.enabled);
    }
    if (config.toolType == constants::tool_type::CircleMeasure) {
        return std::make_unique<CircleMeasureTool>(config.toolId, config.toolName,
                                                   config.outputFeatureId,
                                                   config.circleParams, config.enabled);
    }
    if (config.toolType == constants::tool_type::EdgePairMeasure) {
        return std::make_unique<EdgePairMeasureTool>(config.toolId, config.toolName,
                                                     config.outputFeatureId,
                                                     config.edgePairParams, config.enabled);
    }
    return nullptr;
}

} // namespace tools
