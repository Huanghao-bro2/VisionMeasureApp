#include "log_panel.h"
#include <QPlainTextEdit>
#include <QVBoxLayout>
#include <QDateTime>
#include "common/app_logger.h"

namespace ui {

LogPanel::LogPanel(QWidget* parent) : QWidget(parent) {
    edit_ = new QPlainTextEdit(this);
    edit_->setReadOnly(true);
    edit_->setMaximumBlockCount(2000); // 限制历史行数，避免无限增长
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(edit_);

    // 排队连接：sink 可能在非 GUI 线程触发
    connect(this, &LogPanel::logArrived, this, &LogPanel::onLogArrived,
            Qt::QueuedConnection);
}

void LogPanel::attachToLogger() {
    common::AppLogger::instance().setSink(
        [this](common::LogLevel level, const std::string& msg) {
            emit this->logArrived(static_cast<int>(level), QString::fromStdString(msg));
        });
}

void LogPanel::onLogArrived(int level, const QString& msg) {
    const QString ts = QDateTime::currentDateTime().toString("HH:mm:ss");
    QString tag = "INFO";
    QString color = "#c8c8c8";
    switch (static_cast<common::LogLevel>(level)) {
        case common::LogLevel::Info:  tag = "INFO";  color = "#4fc3f7"; break;
        case common::LogLevel::Warn:  tag = "WARN";  color = "#ffb74d"; break;
        case common::LogLevel::Error: tag = "ERROR"; color = "#ef5350"; break;
    }
    edit_->appendHtml(QString("<span style='color:#888'>[%1]</span> "
                              "<span style='color:%2'>%3</span> %4")
                          .arg(ts, color, tag, msg.toHtmlEscaped()));
}

} // namespace ui
