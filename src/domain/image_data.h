#pragma once
#include <string>

// ============================================================================
// image_data.h —— 图像元数据（设计文档 9.7，修订 FIX-3）
// 只保存图像元数据，不持有像素/HObject。真正的 HALCON HImage 由 ImageManager
// 统一持有；工具运行时通过 ToolContext 获取图像句柄，避免所有模块依赖 HALCON。
// ============================================================================
namespace domain {

struct ImageData {
    std::string filePath;
    int  width    = 0;
    int  height   = 0;
    int  channels = 0;
    bool isValid  = false;
};

} // namespace domain
