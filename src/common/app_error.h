#pragma once
#include <stdexcept>
#include <string>

// ============================================================================
// app_error.h —— 应用层异常与错误码
// 用于项目管理 / 存储 / 图像等业务异常，HALCON 异常单独由 halcon_exception_util 处理
// ============================================================================
namespace app {

enum class ErrorCode {
    None = 0,
    FileNotFound,
    JsonParseError,
    ImageLoadError,
    InvalidParam,
    InvalidRoi,
    HalconError,
    Unknown
};

// 应用统一异常类型
class AppException : public std::runtime_error {
public:
    AppException(ErrorCode code, const std::string& msg)
        : std::runtime_error(msg), code_(code) {}

    ErrorCode code() const noexcept { return code_; }

private:
    ErrorCode code_;
};

} // namespace app
