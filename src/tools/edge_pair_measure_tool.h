#pragma once
#include <string>
#include "i_vision_tool.h"
#include "domain/edge_pair_tool_types.h"

// ============================================================================
// edge_pair_measure_tool.h —— 找一对边工具（设计文档 §22 V0.5）
// 职责：接收图像与 EdgePairToolParams → 校验 → 沿 ROI 主方向布置多个卡尺 →
//       measure_pairs 每卡尺提取第一对边缘 → 两组点分别 fit_line_contour_xld
//       拟合成 line1/line2 → 计算两线距离与中线 → 输出 EdgePairToolResult 与
//       EdgePair2D。不依赖 Qt 控件；所有 HALCON 调用捕获异常。
// ============================================================================
namespace tools {

class EdgePairMeasureTool : public IVisionTool {
public:
    EdgePairMeasureTool(std::string id,
                        std::string name,
                        std::string outputFeatureId,
                        domain::EdgePairToolParams params, bool enabled = true, std::string referenceToolId = {});

    std::string id()   const override { return id_; }
    std::string name() const override { return name_; }
    std::string type() const override;
    std::string lastError()       const override { return lastError_; }
    std::string outputFeatureId() const override { return outputFeatureId_; }
    std::string referenceToolId() const override { return referenceToolId_; }
    void setReferenceToolId(const std::string& toolId) override { referenceToolId_ = toolId; }
    bool enabled() const override { return enabled_; }
    void setEnabled(bool enabled) override { enabled_ = enabled; }
    void clearRuntimeState() override { result_ = {}; lastError_.clear(); runtimeRoi_ = params_.roi; }
    domain::ToolConfig toConfig() const override;

    bool run(ToolContext& ctx) override;

    // 供 UI / 结果表读取具体结果（不进入通用接口，FIX-2 说明）
    const domain::EdgePairToolResult& lastResult() const { return result_; }
    const domain::EdgePairToolParams& params()     const { return params_; }
    const domain::RoiData& runtimeRoi() const { return runtimeRoi_; }
    void  setParams(const domain::EdgePairToolParams& p) { params_ = p; }
    void  setName(const std::string& n) { name_ = n; }

private:
    // 校验参数与 ROI；失败返回 false 并填充 result_.message
    bool validate(int imgWidth, int imgHeight);

    std::string id_;
    std::string name_;
    std::string outputFeatureId_;
    std::string referenceToolId_;
    std::string lastError_;
    bool enabled_ = true;
    domain::EdgePairToolParams params_;
    domain::EdgePairToolResult result_;
    domain::RoiData runtimeRoi_;
};

} // namespace tools
