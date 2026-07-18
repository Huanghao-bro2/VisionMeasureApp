#pragma once
#include <QObject>
#include <QFutureWatcher>
#include <QString>
#include <QStringList>
#include <string>
#include <atomic>
#include <memory>
#include <unordered_set>
#include "manager/project_manager.h"
#include "manager/project_validator.h"
#include "manager/tool_manager.h"
#include "manager/feature_manager.h"
#include "manager/image_manager.h"
#include "manager/measurement_manager.h"
#include "manager/tool_execution_service.h"
#include "tool_presentation_service.h"
#include "tool_parameter_service.h"

// ============================================================================
// vision_controller.h —— 应用控制层（设计文档 8.1）
// 协调 UI、项目、工具、图像、测量与存储：处理新建/打开/保存项目、加载图像、
// 添加/配置/运行工具、运行完整流程。UI 只调用本类，不直接触碰算法与 HALCON。
// ============================================================================
namespace ui {
class ImageViewWidget;
class ToolTreeWidget;
class LineToolParamPanel;
class CircleToolParamPanel;
class EdgePairToolParamPanel;
class TemplateMatchToolParamPanel;
class ResultTableWidget;
}

class QStackedWidget;

namespace app {

class VisionController : public QObject {
    Q_OBJECT
public:
    explicit VisionController(QObject* parent = nullptr);
    ~VisionController() override;

    void setViews(ui::ImageViewWidget* imageView,
                  ui::ToolTreeWidget* toolTree,
                  ui::LineToolParamPanel* paramPanel,
                  ui::CircleToolParamPanel* circlePanel,
                  ui::EdgePairToolParamPanel* edgePairPanel,
                  ui::TemplateMatchToolParamPanel* templatePanel,
                  QStackedWidget* paramStack,
                  ui::ResultTableWidget* resultTable);

    bool hasProject() const { return project_.hasProject(); }
    bool hasImage()   const { return image_.hasImage(); }
    bool isProjectModified() const { return project_.isModified(); }
    QString projectDir() const { return project_.projectDir(); }
    QString projectName() const { return QString::fromStdString(project_.config().projectName); }
    bool saveProjectNow();

    // 当前可用于测量的特征 ID 列表（汇总各工具的输出特征），供 UI 选择
    QStringList availableFeatureIds() const;
    // 仅直线工具输出的特征 ID（供线线距离/夹角测量选择）
    QStringList availableLineFeatureIds() const;
    // 仅找圆工具输出的特征 ID（供半径/直径测量选择）
    QStringList availableCircleFeatureIds() const;
    // 仅找一对边工具输出的特征 ID（供一对边距离测量选择）
    QStringList availableEdgePairFeatureIds() const;
    bool measurementItem(const QString& measurementId, domain::MeasurementItem* item) const;
    bool updateMeasurementItem(const domain::MeasurementItem& item);

public slots:
    // 项目
    void newProject(const QString& dir, const QString& name);
    void openProject(const QString& dir);
    void saveProject();
    void saveProjectAs(const QString& dir);
    void closeProject();

    // 图像
    void loadImage(const QString& path);

    // 工具
    void addLineTool();
    void addCircleTool();
    void addEdgePairTool();
    void addTemplateMatchTool();
    void bindCurrentToolToTemplate();
    void onToolSelected(const QString& toolId);
    void applyCurrentToolParams();
    void saveCurrentToolParams(); // 应用当前参数并立即保存项目
    void drawRoiForCurrentTool();   // 交互式绘制当前工具的 ROI（矩形/圆，按类型分派）
    void runCurrentTool();
    void runAll();
    void cancelRunAll();

    // 测量项（V0.2）
    void addLineLineDistance(const QString& name,
                             const QString& feature1, const QString& feature2,
                             double nominal, double upperTol, double lowerTol,
                             const QString& unit);

    // 测量项：两线夹角（两个直线特征，结果单位为角度 °）
    void addLineAngle(const QString& name,
                      const QString& feature1, const QString& feature2,
                      double nominal, double upperTol, double lowerTol,
                      const QString& unit);

    // 测量项（V0.3）：圆半径 / 直径
    void addCircleMeasurement(const QString& name, const QString& measureType,
                              const QString& feature,
                              double nominal, double upperTol, double lowerTol,
                              const QString& unit);

    // 测量项（V0.4）：圆心距（圆-圆）/ 线到圆心距离（线-圆）
    void addDistanceMeasurement(const QString& name, const QString& measureType,
                                const QString& feature1, const QString& feature2,
                                double nominal, double upperTol, double lowerTol,
                                const QString& unit);

    // 测量项（V0.5）：一对边距离（单个一对边特征）
    void addEdgePairMeasurement(const QString& name, const QString& feature,
                                double nominal, double upperTol, double lowerTol,
                                const QString& unit);

    // 删除：按 ID 删除工具（连同其输出特征）/ 删除测量项
    void removeTool(const QString& toolId);
    void removeMeasurement(const QString& measurementId);

    // 显示 / 结果
    void clearResults();   // 清除叠加结果与结果表（保留图像与 ROI）
    void fitWindow();      // 图像适应窗口
    void originalSize();   // 图像原始大小

signals:
    void status(const QString& msg);
    void projectChanged();
    void busyChanged(bool busy);

private:
    tools::ToolContext makeContext();
    void refreshTree();
    void resetRuntime();   // 清空图像/特征/结果显示（切换项目时）
    // 在图像视图上显示指定工具的 ROI（按类型分派），并刷新
    void showToolRoi(const std::string& toolId);
    // 根据当前选中工具刷新扫描方向/极性提示箭头（无选中则清除）
    void updateScanArrow();
    void presentRunAllResult(const manager::ToolExecutionResult& result);
    void markProjectModified();
    QStringList currentProjectValidationIssues() const;

    manager::ProjectManager     project_;
    manager::ToolManager        tools_;
    manager::FeatureManager     features_;
    manager::ImageManager       image_;
    manager::MeasurementManager measures_;
    manager::ToolExecutionService executionService_;
    ToolPresentationService toolPresentation_;
    ToolParameterService toolParameters_;

    std::string currentToolId_;   // 当前选中工具 ID（单一事实来源）
    std::unordered_set<std::string> ranToolIds_; // 已成功运行、结果仍有效的工具
    QFutureWatcher<manager::ToolExecutionResult> runAllWatcher_;
    std::shared_ptr<std::atomic_bool> cancelRunToken_;
    bool running_ = false;

    ui::ImageViewWidget*      imageView_   = nullptr;
    ui::ToolTreeWidget*       toolTree_    = nullptr;
    ui::LineToolParamPanel*   paramPanel_  = nullptr;
    ui::CircleToolParamPanel* circlePanel_ = nullptr;
    ui::EdgePairToolParamPanel* edgePairPanel_ = nullptr;
    ui::TemplateMatchToolParamPanel* templatePanel_ = nullptr;
    QStackedWidget*           paramStack_  = nullptr;
    ui::ResultTableWidget*    resultTable_ = nullptr;
};

} // namespace app
