#include "halcon_exception_util.h"
#include "HalconCpp.h"

namespace halcon {

std::string formatException(const HalconCpp::HException& e) {
    // ErrorMessage() 返回 HString，Text() 取 C 字符串；ErrorCode() 为错误码
    std::string msg;
    try {
        msg = std::string("HALCON 异常[") + std::to_string((long)e.ErrorCode()) + "]: "
            + e.ErrorMessage().Text();
    } catch (...) {
        msg = "HALCON 未知异常";
    }
    return msg;
}

} // namespace halcon
