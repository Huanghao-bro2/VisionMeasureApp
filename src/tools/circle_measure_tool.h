#pragma once
#include <string>
#include "i_vision_tool.h"
#include "domain/circle_tool_types.h"

// ============================================================================
// circle_measure_tool.h —— 找圆工具（设计文档 §22 V0.3）
// 职责：接收图像与 CircleToolParams → 校验 → 以标称圆为基准沿圆周布置径向卡尺 →
//       measure_pos 提取边缘点 → fit_circle_contour_xld 拟合圆 → 计算拟合误差 →
//       输出 CircleToolResult 与 Circle2D。
// 不依赖 Qt 控件；所有 HALCON 调用捕获异常。
// ============================================================================
namespace tools {

class CircleMeasureTool : public IVisionTool {
public:
    CircleMeasureTool(std::string id,
                      std::string name,
                      std::string outputFeatureId,
                      domain::CircleToolParams params, bool enabled = true, std::string referenceToolId = {});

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
    const domain::CircleToolResult& lastResult() const { return result_; }
    const domain::CircleToolParams& params()     const { return params_; }
    const domain::CircleRoiData& runtimeRoi() const { return runtimeRoi_; }
    void  setParams(const domain::CircleToolParams& p) { params_ = p; }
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
    domain::CircleToolParams params_;
    domain::CircleToolResult result_;
    domain::CircleRoiData runtimeRoi_;
};

} // namespace tools
