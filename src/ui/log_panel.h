#pragma once
#include <QWidget>

class QPlainTextEdit;

// ============================================================================
// log_panel.h —— 日志窗口（设计文档 8.2 / 19）
// 注册为 AppLogger 的 sink，把底层日志显示到界面。日志可能来自非 GUI 线程，
// 因此内部通过排队信号切回 GUI 线程再追加，保证线程安全。
// ============================================================================
namespace ui {

class LogPanel : public QWidget {
    Q_OBJECT
public:
    explicit LogPanel(QWidget* parent = nullptr);

    // 把本面板接入全局日志器（进程内调用一次）
    void attachToLogger();

signals:
    // 内部信号：从任意线程发出，排队到 GUI 线程
    void logArrived(int level, const QString& msg);

private slots:
    void onLogArrived(int level, const QString& msg);

private:
    QPlainTextEdit* edit_ = nullptr;
};

} // namespace ui
