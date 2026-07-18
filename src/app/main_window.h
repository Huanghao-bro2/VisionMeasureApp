#pragma once
#include <QMainWindow>
#include <QByteArray>

// ============================================================================
// main_window.h —— 主窗口（设计文档 8.1）
// 创建菜单栏/工具栏、图像区、工具树、参数面板、结果表、日志窗口，
// 把用户操作转发给 VisionController。不直接编写 HALCON 算法。
// ============================================================================
class QDockWidget;
class QLabel;
class QStackedWidget;
class QCloseEvent;
class QMenu;

namespace ui {
class ImageViewWidget;
class ToolTreeWidget;
class LineToolParamPanel;
class CircleToolParamPanel;
class EdgePairToolParamPanel;
class TemplateMatchToolParamPanel;
class ResultTableWidget;
class LogPanel;
}

namespace app {

class VisionController;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onNewProject();
    void onOpenProject();
    void onSaveProjectAs();
    void onCloseProject();
    void onLoadImage();
    void onAddLineLineDistance();
    void onAddLineAngle();
    void onAddCircleMeasurement();
    void onAddDistanceMeasurement();
    void onAddEdgePairMeasurement();
    void onEditMeasurement(const QString& measurementId);
    void onAbout();
    void onRestoreDefaultLayout();   // 恢复停靠面板/工具栏的默认布局

protected:
    void showEvent(QShowEvent* e) override;   // 首次显示后捕获默认布局
    void closeEvent(QCloseEvent* e) override;

private:
    void createCentral();
    void createDocks();
    void createActions();
    void wireSignals();
    bool confirmSaveIfModified();
    void updateProjectWindowTitle();
    void addRecentProject(const QString& projectDir);
    void refreshRecentProjectsMenu();
    void openRecentProject(const QString& projectDir);

    VisionController*        controller_  = nullptr;
    ui::ImageViewWidget*     imageView_   = nullptr;
    ui::ToolTreeWidget*      toolTree_    = nullptr;
    ui::LineToolParamPanel*  paramPanel_  = nullptr;
    ui::CircleToolParamPanel* circlePanel_ = nullptr;
    ui::EdgePairToolParamPanel* edgePairPanel_ = nullptr;
    ui::TemplateMatchToolParamPanel* templatePanel_ = nullptr;
    QStackedWidget*          paramStack_  = nullptr;
    ui::ResultTableWidget*   resultTable_ = nullptr;
    ui::LogPanel*            logPanel_    = nullptr;

    QLabel*                  zoomLabel_   = nullptr;  // 图像操作栏的缩放百分比显示

    QDockWidget*             leftDock_    = nullptr;
    QDockWidget*             rightDock_   = nullptr;
    QDockWidget*             bottomDock_  = nullptr;
    QMenu*                   recentProjectsMenu_ = nullptr;

    QByteArray               defaultLayoutState_;   // 首次显示时捕获的默认停靠布局
    bool                     defaultLayoutCaptured_ = false;
};

} // namespace app
