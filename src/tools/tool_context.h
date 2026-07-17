#pragma once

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

struct ToolContext {
    manager::ImageManager*   imageManager   = nullptr; // 取当前图像句柄
    manager::FeatureManager* featureManager = nullptr; // 回填输出特征
};

} // namespace tools
