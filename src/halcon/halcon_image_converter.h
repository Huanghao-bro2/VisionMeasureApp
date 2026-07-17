#pragma once
#include <string>
#include "HalconCpp.h"

// ============================================================================
// halcon_image_converter.h —— HALCON 图像读取/转换辅助（设计文档 8.8）
// 隔离 HALCON 图像相关代码。V0.1 提供从文件读取图像并查询尺寸/通道数。
// ============================================================================
namespace halcon {

// 从文件读取图像到 HALCON HObject，并返回宽/高/通道数。
// 成功返回 true；失败返回 false 并填充 err（已捕获 HALCON 异常）。
bool readImageFile(const std::string& path,
                   HalconCpp::HObject& outImage,
                   int& width, int& height, int& channels,
                   std::string& err);

} // namespace halcon
