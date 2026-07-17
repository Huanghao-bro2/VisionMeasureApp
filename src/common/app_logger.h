#pragma once
#include <string>
#include <functional>
#include <mutex>

// ============================================================================
// app_logger.h —— 简单日志器（设计文档 19）
// 输出到控制台，并通过回调把日志转发到 UI 的日志窗口（LogPanel）。
// 不依赖 Qt，保持 common 层独立；UI 层注册回调即可接收。
// ============================================================================
namespace common {

enum class LogLevel { Info, Warn, Error };

class AppLogger {
public:
    using Sink = std::function<void(LogLevel, const std::string&)>;

    static AppLogger& instance();

    // 注册一个日志接收回调（如 UI 的 LogPanel）
    void setSink(Sink sink);

    void info(const std::string& msg);
    void warn(const std::string& msg);
    void error(const std::string& msg);

private:
    AppLogger() = default;
    void log(LogLevel level, const std::string& msg);

    Sink sink_;
    std::mutex mutex_;
};

// 便捷宏
#define LOG_INFO(msg)  ::common::AppLogger::instance().info(msg)
#define LOG_WARN(msg)  ::common::AppLogger::instance().warn(msg)
#define LOG_ERROR(msg) ::common::AppLogger::instance().error(msg)

} // namespace common
