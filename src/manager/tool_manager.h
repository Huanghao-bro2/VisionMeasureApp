#pragma once
#include <memory>
#include <vector>
#include <string>
#include "tools/i_vision_tool.h"
#include "tools/tool_context.h"
#include "domain/project_types.h"
#include "common/id_generator.h"

// ============================================================================
// tool_manager.h —— 工具管理（设计文档 8.5 / 11.3）
// 根据 project.json 的 tool_configs 创建、管理和运行工具。
// 新增工具类型时在此扩展 create()，不影响 MainWindow（设计文档验收标准 22）。
// ============================================================================
namespace manager {

class ToolManager {
public:
    // 清空所有工具（切换项目时调用）
    void clear();
    void clearRuntimeStates();

    // 根据项目配置重建工具集合
    void buildFromConfig(const domain::ProjectConfig& cfg);

    // 添加一个找直线工具，返回工具 ID（ID 由 idGen 分配）
    std::string addLineTool(const std::string& name,
                            const domain::LineToolParams& params,
                            common::IdGenerator& idGen);

    // 添加一个找圆工具，返回工具 ID（ID 由 idGen 分配）
    std::string addCircleTool(const std::string& name,
                              const domain::CircleToolParams& params,
                              common::IdGenerator& idGen);

    // 添加一个找一对边工具，返回工具 ID（ID 由 idGen 分配）
    std::string addEdgePairTool(const std::string& name,
                                const domain::EdgePairToolParams& params,
                                common::IdGenerator& idGen);
    std::string addTemplateMatchTool(const std::string& name,
                                     const domain::TemplateMatchToolParams& params,
                                     common::IdGenerator& idGen);

    // 删除指定工具（按 ID）；找到并移除返回 true，否则 false
    bool removeTool(const std::string& toolId);

    // 运行指定工具
    bool runTool(const std::string& toolId, tools::ToolContext& ctx);

    // 访问
    tools::IVisionTool*         tool(const std::string& toolId) const;
    const std::vector<std::unique_ptr<tools::IVisionTool>>& all() const { return tools_; }
    size_t count() const { return tools_.size(); }

    // 导出为 ToolConfig 列表（保存项目时用）
    std::vector<domain::ToolConfig> exportConfigs() const;

private:
    std::vector<std::unique_ptr<tools::IVisionTool>> tools_;
};

} // namespace manager
