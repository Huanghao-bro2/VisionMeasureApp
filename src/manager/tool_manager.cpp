#include "tool_manager.h"
#include "tools/tool_factory.h"
#include "common/constants.h"
#include "common/app_logger.h"

namespace manager {

void ToolManager::clear() {
    tools_.clear();
}

void ToolManager::clearRuntimeStates() {
    for (const auto& tool : tools_)
        tool->clearRuntimeState();
}

void ToolManager::buildFromConfig(const domain::ProjectConfig& cfg) {
    tools_.clear();
    for (const auto& tc : cfg.toolConfigs) {
        if (auto tool = tools::ToolFactory::create(tc)) {
            tools_.push_back(std::move(tool));
        } else {
            LOG_WARN("暂不支持的工具类型，已跳过：" + tc.toolType);
        }
    }
}

std::string ToolManager::addLineTool(const std::string& name,
                                     const domain::LineToolParams& params,
                                     common::IdGenerator& idGen) {
    const std::string toolId = idGen.next("LineTool");
    const std::string featId = idGen.next("Line");
    domain::ToolConfig config;
    config.toolId = toolId; config.toolName = name;
    config.toolType = constants::tool_type::LineMeasure;
    config.outputFeatureId = featId; config.params = params; config.roi = params.roi;
    tools_.push_back(tools::ToolFactory::create(config));
    LOG_INFO("已添加找直线工具：" + toolId + "（输出特征 " + featId + "）");
    return toolId;
}

std::string ToolManager::addCircleTool(const std::string& name,
                                       const domain::CircleToolParams& params,
                                       common::IdGenerator& idGen) {
    const std::string toolId = idGen.next("CircleTool");
    const std::string featId = idGen.next("Circle");
    domain::ToolConfig config;
    config.toolId = toolId; config.toolName = name;
    config.toolType = constants::tool_type::CircleMeasure;
    config.outputFeatureId = featId; config.circleParams = params;
    tools_.push_back(tools::ToolFactory::create(config));
    LOG_INFO("已添加找圆工具：" + toolId + "（输出特征 " + featId + "）");
    return toolId;
}

std::string ToolManager::addEdgePairTool(const std::string& name,
                                         const domain::EdgePairToolParams& params,
                                         common::IdGenerator& idGen) {
    const std::string toolId = idGen.next("EdgePairTool");
    const std::string featId = idGen.next("EdgePair");
    domain::ToolConfig config;
    config.toolId = toolId; config.toolName = name;
    config.toolType = constants::tool_type::EdgePairMeasure;
    config.outputFeatureId = featId; config.edgePairParams = params;
    tools_.push_back(tools::ToolFactory::create(config));
    LOG_INFO("已添加找一对边工具：" + toolId + "（输出特征 " + featId + "）");
    return toolId;
}

std::string ToolManager::addTemplateMatchTool(const std::string& name,
                                              const domain::TemplateMatchToolParams& params,
                                              common::IdGenerator& idGen) {
    const std::string toolId = idGen.next("TemplateTool");
    domain::ToolConfig config;
    config.toolId = toolId; config.toolName = name;
    config.toolType = constants::tool_type::TemplateMatch;
    config.outputFeatureId = idGen.next("TemplatePose");
    config.templateMatchParams = params;
    tools_.push_back(tools::ToolFactory::create(config));
    LOG_INFO("已添加模板定位工具：" + toolId);
    return toolId;
}

bool ToolManager::removeTool(const std::string& toolId) {
    for (auto it = tools_.begin(); it != tools_.end(); ++it) {
        if ((*it)->id() == toolId) {
            tools_.erase(it);
            LOG_INFO("已删除工具：" + toolId);
            return true;
        }
    }
    LOG_WARN("删除失败：找不到工具 " + toolId);
    return false;
}

bool ToolManager::runTool(const std::string& toolId, tools::ToolContext& ctx) {
    tools::IVisionTool* t = tool(toolId);
    if (!t) {
        LOG_WARN("运行失败：找不到工具 " + toolId);
        return false;
    }
    return t->run(ctx);
}

tools::IVisionTool* ToolManager::tool(const std::string& toolId) const {
    for (const auto& t : tools_)
        if (t->id() == toolId) return t.get();
    return nullptr;
}

std::vector<domain::ToolConfig> ToolManager::exportConfigs() const {
    std::vector<domain::ToolConfig> out;
    out.reserve(tools_.size());
    for (const auto& t : tools_) {
        out.push_back(t->toConfig());
    }
    return out;
}

} // namespace manager
