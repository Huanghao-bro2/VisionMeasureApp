#pragma once
#include <QWidget>
#include <QString>
#include "domain/line_tool_types.h"

class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QComboBox;
class QPushButton;

// ============================================================================
// line_tool_param_panel.h —— 找直线工具参数面板（设计文档 8.2）
// 显示并编辑当前工具的名称、ROI（旋转矩形）与卡尺参数。
// “应用参数”回写工具配置，“运行”触发本工具执行。角度以度显示、内部存弧度。
// ============================================================================
namespace ui {

class LineToolParamPanel : public QWidget {
    Q_OBJECT
public:
    explicit LineToolParamPanel(QWidget* parent = nullptr);

    // 载入某工具的名称与参数
    void setToolInfo(const QString& toolId, const QString& name,
                     const domain::LineToolParams& params);
    void clearPanel();

    QString                currentToolId() const { return toolId_; }
    QString                toolName()      const;
    domain::LineToolParams params()        const;

signals:
    void parametersEdited();
    void saveRequested();
    void runRequested();
    void clearResultsRequested();

private:
    QString toolId_;

    QLineEdit*      nameEdit_    = nullptr;
    QDoubleSpinBox* roiRow_      = nullptr;
    QDoubleSpinBox* roiCol_      = nullptr;
    QDoubleSpinBox* roiPhiDeg_   = nullptr;
    QDoubleSpinBox* roiLen1_     = nullptr;
    QDoubleSpinBox* roiLen2_     = nullptr;
    QSpinBox*       caliperCount_ = nullptr;
    QDoubleSpinBox* caliperLen_  = nullptr;
    QDoubleSpinBox* caliperWid_  = nullptr;
    QDoubleSpinBox* sigma_       = nullptr;
    QDoubleSpinBox* threshold_   = nullptr;
    QComboBox*      transition_  = nullptr;
    QComboBox*      select_      = nullptr;
    QDoubleSpinBox* maxFitErr_   = nullptr;
    QSpinBox*       minPts_      = nullptr;
    QPushButton*    saveBtn_     = nullptr;
    QPushButton*    runBtn_      = nullptr;
    QPushButton*    clearResultsBtn_ = nullptr;
};

} // namespace ui
