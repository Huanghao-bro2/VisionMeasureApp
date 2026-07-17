#include "tool_tree_widget.h"
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QMenu>
#include <QAction>
#include <QPoint>

namespace ui {

namespace { constexpr int kToolIdRole = Qt::UserRole + 1; }

ToolTreeWidget::ToolTreeWidget(QWidget* parent) : QWidget(parent) {
    tree_ = new QTreeWidget(this);
    tree_->setHeaderLabels({"工具 / 测量项"});
    tree_->setColumnCount(1);
    tree_->setContextMenuPolicy(Qt::CustomContextMenu);

    toolsRoot_    = new QTreeWidgetItem(tree_, QStringList{"工具"});
    measuresRoot_ = new QTreeWidgetItem(tree_, QStringList{"测量项"});
    toolsRoot_->setExpanded(true);
    measuresRoot_->setExpanded(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(tree_);

    connect(tree_, &QTreeWidget::itemSelectionChanged,
            this, &ToolTreeWidget::onSelectionChanged);
    connect(tree_, &QTreeWidget::customContextMenuRequested,
            this, &ToolTreeWidget::onContextMenu);
    connect(tree_, &QTreeWidget::itemDoubleClicked,
            this, &ToolTreeWidget::onItemDoubleClicked);
}

void ToolTreeWidget::onItemDoubleClicked(QTreeWidgetItem* item, int) {
    if (!item || item->parent() != measuresRoot_) return;
    const QString id = item->data(0, kToolIdRole).toString();
    if (!id.isEmpty()) emit measurementDoubleClicked(id);
}

void ToolTreeWidget::setContent(const std::vector<Entry>& tools,
                                const std::vector<Entry>& measurements) {
    // 清空旧子节点（切换项目/刷新时）
    for (auto* root : {toolsRoot_, measuresRoot_}) {
        while (root->childCount() > 0) {
            delete root->takeChild(0);
        }
    }
    for (const auto& t : tools) {
        auto* item = new QTreeWidgetItem(toolsRoot_,
                                         QStringList{QString("%1 [%2]").arg(t.second, t.first)});
        item->setData(0, kToolIdRole, t.first);
    }
    for (const auto& m : measurements) {
        auto* item = new QTreeWidgetItem(measuresRoot_,
                            QStringList{QString("%1 [%2]").arg(m.second, m.first)});
        item->setData(0, kToolIdRole, m.first);
    }
    toolsRoot_->setExpanded(true);
    measuresRoot_->setExpanded(true);
}

void ToolTreeWidget::selectTool(const QString& toolId) {
    for (int i = 0; i < toolsRoot_->childCount(); ++i) {
        auto* item = toolsRoot_->child(i);
        if (item->data(0, kToolIdRole).toString() == toolId) {
            tree_->setCurrentItem(item);
            return;
        }
    }
}

void ToolTreeWidget::onSelectionChanged() {
    auto* item = tree_->currentItem();
    if (!item) return;
    // 仅工具节点触发 toolSelected；测量节点也存有 ID，需按父节点区分类型，
    // 避免选中测量项时误加载工具参数、清空图像叠加层。
    if (item->parent() != toolsRoot_) return;
    const QString id = item->data(0, kToolIdRole).toString();
    if (!id.isEmpty()) emit toolSelected(id);
}

void ToolTreeWidget::onContextMenu(const QPoint& pos) {
    auto* item = tree_->itemAt(pos);
    if (!item) return;
    const QString id = item->data(0, kToolIdRole).toString();
    if (id.isEmpty()) return;   // 根节点无 ID，不弹菜单

    QMenu menu(this);
    if (item->parent() == toolsRoot_) {
        QAction* del = menu.addAction("删除工具");
        if (menu.exec(tree_->viewport()->mapToGlobal(pos)) == del)
            emit deleteToolRequested(id);
    } else if (item->parent() == measuresRoot_) {
        QAction* del = menu.addAction("删除测量项");
        if (menu.exec(tree_->viewport()->mapToGlobal(pos)) == del)
            emit deleteMeasurementRequested(id);
    }
}

} // namespace ui
