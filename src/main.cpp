#include <QApplication>
#include <QFile>
#include "app/main_window.h"
#include "common/app_logger.h"

// ============================================================================
// main.cpp —— 程序入口（设计文档 8.1）
// 创建 Qt 应用与主窗口。日志窗口在 MainWindow 内接入 AppLogger。
// ============================================================================
int main(int argc, char* argv[]) {
    QApplication qtApp(argc, argv);
    QApplication::setApplicationName("VisionMeasureApp");

    // 加载全局样式（设计文档 §7 resources/qss）
    QFile styleFile(":/qss/app_style.qss");
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qtApp.setStyleSheet(QString::fromUtf8(styleFile.readAll()));
        styleFile.close();
    }

    app::MainWindow window;
    window.show();

    LOG_INFO("工业尺寸测量上位机 V0.1 已启动");
    return qtApp.exec();
}
