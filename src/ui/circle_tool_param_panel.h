#pragma once
#include <QWidget>
#include <QString>
#include "domain/circle_tool_types.h"

class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QComboBox;
class QPushButton;

// ============================================================================
// circle_tool_param_panel.h —— 找圆工具参数面板（设计文档 §22 V0.3）
// 显示并编辑当前工具的名称、圆 ROI（圆心 + 半径）与径向卡尺参数。
// “应用参数”回写工具配置，“运行”触发本工具执行。
// ============================================================================
namespace ui {

class CircleToolParamPanel : public QWidget {
    Q_OBJECT
public:
    explicit CircleToolParamPanel(QWidget* parent = nullptr);

    // 载入某工具的名称与参数
    void setToolInfo(const QString& toolId, const QString& name,
                     const domain::CircleToolParams& params);
    void clearPanel();

    QString                  currentToolId() const { return toolId_; }
    QString                  toolName()      const;
    domain::CircleToolParams params()        const;

signals:
    void parametersEdited();
    void saveRequested();
    void runRequested();
    void clearResultsRequested();

private:
    QString toolId_;

    QLineEdit*      nameEdit_     = nullptr;
    QDoubleSpinBox* roiRow_       = nullptr;
    QDoubleSpinBox* roiCol_       = nullptr;
    QDoubleSpinBox* roiRadius_    = nullptr;
    QSpinBox*       caliperCount_ = nullptr;
    QDoubleSpinBox* caliperLen_   = nullptr;
    QDoubleSpinBox* caliperWid_   = nullptr;
    QDoubleSpinBox* sigma_        = nullptr;
    QDoubleSpinBox* threshold_    = nullptr;
    QComboBox*      transition_   = nullptr;
    QComboBox*      select_       = nullptr;
    QDoubleSpinBox* maxFitErr_    = nullptr;
    QSpinBox*       minPts_       = nullptr;
    QPushButton*    saveBtn_      = nullptr;
    QPushButton*    runBtn_       = nullptr;
    QPushButton*    clearResultsBtn_ = nullptr;
};

} // namespace ui
