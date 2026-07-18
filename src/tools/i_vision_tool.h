#pragma once
#include <string>
#include "domain/tool_config_types.h"

// ============================================================================
// i_vision_tool.h —— 视觉工具统一接口（设计文档 13，修订 FIX-2）
// 工具只负责从图像提取几何特征，不依赖 Qt 控件。
// run() 从 ctx 取图像执行算法，成功时把输出特征写入 ctx.featureManager。
// ============================================================================
namespace tools {

struct ToolContext;

class IVisionTool {
public:
    virtual ~IVisionTool() = default;

    virtual std::string id()   const = 0;   // 工具 ID，如 LineTool_001
    virtual std::string name() const = 0;   // 工具名称
    virtual std::string type() const = 0;   // 工具类型，见 constants::tool_type

    // 运行工具：从 ctx 取图像执行算法，并把输出特征回填 ctx.featureManager
    virtual bool run(ToolContext& ctx) = 0;

    virtual std::string lastError()       const = 0; // 失败原因
    virtual std::string outputFeatureId() const = 0; // 输出特征 ID
    virtual std::string referenceToolId() const = 0;
    virtual void setReferenceToolId(const std::string& toolId) = 0;
    virtual bool enabled() const = 0;
    virtual void setEnabled(bool enabled) = 0;
    // 图像切换或清除结果时调用，禁止上一张图的运行结果继续显示。
    virtual void clearRuntimeState() = 0;
    virtual domain::ToolConfig toConfig() const = 0;
};

} // namespace tools
