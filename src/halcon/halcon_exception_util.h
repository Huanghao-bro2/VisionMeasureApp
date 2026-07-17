#pragma once
#include <string>

// ============================================================================
// halcon_exception_util.h —— HALCON 异常转换（设计文档 18.5）
// 要求：所有 HALCON 算子调用必须捕获 HException，不得穿透到 Qt 事件循环。
// 本工具把 HException 转换为可读的错误信息字符串。
// 前向声明 HException 以避免在头文件引入 HALCON 依赖。
// ============================================================================
namespace HalconCpp { class HException; }

namespace halcon {

// 将 HALCON 异常格式化为中文可读信息
std::string formatException(const HalconCpp::HException& e);

} // namespace halcon
