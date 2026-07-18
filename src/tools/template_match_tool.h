#pragma once

#include <string>

#include "domain/template_match_tool_types.h"
#include "i_vision_tool.h"

// ============================================================================
// template_match_tool.h —— 模板定位工具
//
// 职责：
// - 使用示教 ROI 创建并保存 HALCON Shape Model；
// - 在当前图像中查找模型，输出位置、旋转角度与匹配分数；
// - 结果可作为其他工具 ROI 自动跟随的坐标基准。
// ============================================================================
namespace tools {

class TemplateMatchTool final : public IVisionTool {
public:
    TemplateMatchTool(std::string id,
                      std::string name,
                      std::string featureId,
                      domain::TemplateMatchToolParams params,
                      bool enabled = true,
                      std::string referenceToolId = {});

    std::string id() const override { return id_; }
    std::string name() const override { return name_; }
    std::string type() const override;
    std::string lastError() const override { return lastError_; }
    std::string outputFeatureId() const override { return featureId_; }
    std::string referenceToolId() const override { return referenceToolId_; }
    bool enabled() const override { return enabled_; }

    void setReferenceToolId(const std::string& toolId) override { referenceToolId_ = toolId; }
    void setEnabled(bool enabled) override { enabled_ = enabled; }
    void clearRuntimeState() override { result_ = {}; lastError_.clear(); }
    void setName(const std::string& name) { name_ = name; }
    void setParams(const domain::TemplateMatchToolParams& params) { params_ = params; }

    // 在当前图像的 ROI 内创建 Shape Model，并写入 modelPath。
    bool teach(ToolContext& context, const std::string& modelPath);
    bool run(ToolContext& context) override;

    domain::ToolConfig toConfig() const override;
    const domain::TemplateMatchToolParams& params() const { return params_; }
    const domain::TemplateMatchResult& lastResult() const { return result_; }

private:
    std::string id_;
    std::string name_;
    std::string featureId_;
    std::string referenceToolId_;
    std::string lastError_;
    bool enabled_ = true;

    domain::TemplateMatchToolParams params_;
    domain::TemplateMatchResult result_;
};

} // namespace tools
