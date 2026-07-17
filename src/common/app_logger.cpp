#include "app_logger.h"
#include <iostream>
#include <ctime>
#include <cstdio>

namespace common {

AppLogger& AppLogger::instance() {
    static AppLogger inst;
    return inst;
}

void AppLogger::setSink(Sink sink) {
    std::lock_guard<std::mutex> lk(mutex_);
    sink_ = std::move(sink);
}

void AppLogger::info(const std::string& msg)  { log(LogLevel::Info, msg); }
void AppLogger::warn(const std::string& msg)  { log(LogLevel::Warn, msg); }
void AppLogger::error(const std::string& msg) { log(LogLevel::Error, msg); }

void AppLogger::log(LogLevel level, const std::string& msg) {
    // 时间戳
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char ts[32];
    std::strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &tm);

    const char* tag = level == LogLevel::Error ? "ERROR"
                    : level == LogLevel::Warn  ? "WARN " : "INFO ";

    std::string line = std::string("[") + ts + "][" + tag + "] " + msg;

    // 控制台输出
    std::cout << line << std::endl;

    // 转发到 UI（如已注册）
    Sink sinkCopy;
    {
        std::lock_guard<std::mutex> lk(mutex_);
        sinkCopy = sink_;
    }
    if (sinkCopy)
        sinkCopy(level, line);
}

} // namespace common
