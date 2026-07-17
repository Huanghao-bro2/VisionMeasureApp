#include "result_table_widget.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QColor>
#include "common/constants.h"

namespace ui {

namespace {
QTableWidgetItem* item(const QString& text) {
    auto* it = new QTableWidgetItem(text);
    it->setFlags(it->flags() & ~Qt::ItemIsEditable);
    return it;
}
} // namespace

ResultTableWidget::ResultTableWidget(QWidget* parent) : QWidget(parent) {
    toolTable_ = new QTableWidget(this);
    toolTable_->setColumnCount(5);
    toolTable_->setHorizontalHeaderLabels({"工具ID", "名称", "状态", "边缘点数", "拟合误差(px)"});
    toolTable_->horizontalHeader()->setStretchLastSection(true);
    toolTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    measureTable_ = new QTableWidget(this);
    measureTable_->setColumnCount(8);
    measureTable_->setHorizontalHeaderLabels(
        {"测量项", "类型", "测量值", "标称", "下限", "上限", "单位", "判定"});
    measureTable_->horizontalHeader()->setStretchLastSection(true);
    measureTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 不再自套 QTabWidget：两张表格通过 toolTable()/measureTable() 由外部作为独立标签页放置，
    // 从而消除“外层 Tab + 内层 Tab”双层嵌套导致的高度浪费。
}

void ResultTableWidget::clearAll() {
    toolTable_->setRowCount(0);
    measureTable_->setRowCount(0);
}

void ResultTableWidget::upsertToolResult(const QString& toolId, const QString& toolName,
                                         const domain::LineToolResult& r) {
    upsertToolResult(toolId, toolName, r.success,
                     static_cast<int>(r.edgePoints.size()),
                     r.fittedLine.fitError, QString::fromStdString(r.message));
}

void ResultTableWidget::upsertToolResult(const QString& toolId, const QString& toolName,
                                         bool success, int edgePointCount,
                                         double fitError, const QString& message) {
    int row = -1;
    for (int i = 0; i < toolTable_->rowCount(); ++i) {
        if (toolTable_->item(i, 0) && toolTable_->item(i, 0)->text() == toolId) { row = i; break; }
    }
    if (row < 0) { row = toolTable_->rowCount(); toolTable_->insertRow(row); }

    const QString status = success ? "成功" : "失败";
    toolTable_->setItem(row, 0, item(toolId));
    toolTable_->setItem(row, 1, item(toolName));
    auto* statusItem = item(status);
    statusItem->setForeground(success ? QColor("#2e7d32") : QColor("#c62828"));
    toolTable_->setItem(row, 2, statusItem);
    toolTable_->setItem(row, 3, item(QString::number(edgePointCount)));
    toolTable_->setItem(row, 4, item(success ? QString::number(fitError, 'f', 3) : message));
    toolTable_->resizeColumnsToContents();
}

void ResultTableWidget::setMeasurementResults(const std::vector<domain::MeasurementResult>& results) {
    measureTable_->setRowCount(0);
    for (const auto& r : results) {
        const int row = measureTable_->rowCount();
        measureTable_->insertRow(row);
        measureTable_->setItem(row, 0, item(QString::fromStdString(r.measurementName)));
        measureTable_->setItem(row, 1, item(QString::fromStdString(r.measurementType)));
        measureTable_->setItem(row, 2, item(QString::number(r.value, 'f', 3)));
        measureTable_->setItem(row, 3, item(QString::number(r.nominalValue, 'f', 3)));
        measureTable_->setItem(row, 4, item(QString::number(r.lowerLimit, 'f', 3)));
        measureTable_->setItem(row, 5, item(QString::number(r.upperLimit, 'f', 3)));
        measureTable_->setItem(row, 6, item(QString::fromStdString(r.unit)));

        auto* statusItem = item(QString::fromStdString(r.status));
        if (r.status == constants::judge_status::OK)      statusItem->setForeground(QColor("#2e7d32"));
        else if (r.status == constants::judge_status::NG) statusItem->setForeground(QColor("#c62828"));
        else                                              statusItem->setForeground(QColor("#f9a825"));
        measureTable_->setItem(row, 7, statusItem);
    }
    measureTable_->resizeColumnsToContents();
}

} // namespace ui
