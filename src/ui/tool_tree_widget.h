#pragma once
#include <QWidget>
#include <vector>
#include <utility>
#include <QString>

class QTreeWidget;
class QTreeWidgetItem;
class QPoint;

// ============================================================================
// tool_tree_widget.h —— 工具树（设计文档 8.2）
// 显示当前项目的工具流程与测量项。选中某工具时发出 toolSelected(id)，
// 由 VisionController 把该工具参数加载到参数面板。仅展示，不碰算法。
// ============================================================================
namespace ui {

class ToolTreeWidget : public QWidget {
    Q_OBJECT
public:
    explicit ToolTreeWidget(QWidget* parent = nullptr);

    using Entry = std::pair<QString, QString>; // (id, 显示名)

    // 刷新工具与测量项列表
    void setContent(const std::vector<Entry>& tools,
                    const std::vector<Entry>& measurements);

    void selectTool(const QString& toolId);

signals:
    void toolSelected(const QString& toolId);
    // 双击测量项时请求编辑；工具项仍保持单击选中行为。
    void measurementDoubleClicked(const QString& measurementId);
    // 右键菜单请求删除工具 / 测量项（由 VisionController 执行）
    void deleteToolRequested(const QString& toolId);
    void deleteMeasurementRequested(const QString& measurementId);

private slots:
    void onSelectionChanged();
    void onContextMenu(const QPoint& pos);
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);

private:
    QTreeWidget*     tree_        = nullptr;
    QTreeWidgetItem* toolsRoot_   = nullptr;
    QTreeWidgetItem* measuresRoot_ = nullptr;
};

} // namespace ui
