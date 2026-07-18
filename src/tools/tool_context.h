#pragma once
#include <string>

// ============================================================================
// tool_context.h —— 工具运行上下文（设计文档 13，修订 FIX-2 / FIX-3）
// 承载工具运行所需的“输入图像来源”与“特征回填出口”，使 run() 既能取到
// 当前 HALCON 图像，又能把输出几何特征写入 FeatureManager。
// ============================================================================
namespace manager {
class ImageManager;    // 持有当前 HImage（FIX-3）
class FeatureManager;  // 保存几何特征（FIX-2）
}

namespace tools {

struct RoiTransform {
    bool valid = false;
    double referenceRow = 0.0, referenceCol = 0.0;
    double targetRow = 0.0, targetCol = 0.0;
    double angle = 0.0;
};

struct ToolContext {
    manager::ImageManager*   imageManager   = nullptr; // 取当前图像句柄
    manager::FeatureManager* featureManager = nullptr; // 回填输出特征
    std::string projectDir;                            // 项目根目录（模型等项目资源使用）
    RoiTransform roiTransform;                         // 当前工具运行时的 ROI 坐标变换
};

} // namespace tools
