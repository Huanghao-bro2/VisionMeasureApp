#pragma once
#include <string>
#include "domain/image_data.h"
#include "HalconCpp.h"

// ============================================================================
// image_manager.h —— 当前图像管理（设计文档 8.5，修订 FIX-3）
// 加载并持有当前图像的 HALCON HImage，统一图像生命周期；工具通过 ToolContext
// 获取图像句柄，避免各模块都依赖 HALCON，也避免每次运行都重读磁盘。
// ============================================================================
namespace manager {

class ImageManager {
public:
    // 从文件加载图像（内部调用 halcon::readImageFile，已捕获异常）
    // 成功返回 true；失败返回 false 并填充 err。
    bool loadFromFile(const std::string& path, std::string& err);

    bool hasImage() const { return valid_; }

    // 当前 HALCON 图像句柄（仅在 hasImage() 为 true 时有效）
    const HalconCpp::HObject& image() const { return image_; }

    // 当前图像元数据
    const domain::ImageData& info() const { return info_; }

    // 清空当前图像（切换项目时调用）
    void clear();

private:
    HalconCpp::HObject image_;
    domain::ImageData  info_;
    bool               valid_ = false;
};

} // namespace manager
