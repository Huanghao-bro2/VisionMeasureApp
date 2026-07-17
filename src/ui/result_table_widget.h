#pragma once
#include <QWidget>
#include <QString>
#include <vector>
#include "domain/line_tool_types.h"
#include "domain/measurement_types.h"

class QTableWidget;

// ============================================================================
// result_table_widget.h —— 结果显示（设计文档 8.2）
// 分两页：工具结果（找线成功/边缘点数/拟合误差）与测量结果（值/公差/判定）。
// ============================================================================
namespace ui {

class ResultTableWidget : public QWidget {
    Q_OBJECT
public:
    explicit ResultTableWidget(QWidget* parent = nullptr);

    void clearAll();

    // 按工具 ID 更新/插入一行工具结果
    void upsertToolResult(const QString& toolId, const QString& toolName,
                          const domain::LineToolResult& r);

    // 通用重载：供不同工具类型（找线/找圆等）复用同一张工具结果表
    void upsertToolResult(const QString& toolId, const QString& toolName,
                          bool success, int edgePointCount,
                          double fitError, const QString& message);

    // 重建测量结果表
    void setMeasurementResults(const std::vector<domain::MeasurementResult>& results);

    // 暴露两张表格，供外部作为独立标签页直接放置（打平标签层级，避免双层 Tab 嵌套）
    QTableWidget* toolTable() const { return toolTable_; }
    QTableWidget* measureTable() const { return measureTable_; }

private:
    QTableWidget* toolTable_    = nullptr;
    QTableWidget* measureTable_ = nullptr;
};

} // namespace ui
