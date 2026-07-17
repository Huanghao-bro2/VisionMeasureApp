#pragma once
#include <QDialog>
#include <QString>
#include <QStringList>
#include "domain/measurement_types.h"

class QLabel;
class QLineEdit;
class QComboBox;
class QDoubleSpinBox;

// ============================================================================
// distance_measurement_dialog.h —— 距离测量项配置对话框（设计文档 22 / V0.4）
// 统一处理圆心距（圆→圆）与线到圆心距离（线→圆）：
//   - 类型下拉切换，两个特征下拉按类型加载圆/直线候选；
//   - 配置名称/标称值/上下公差/单位并做基本校验。
// 对话框只收集参数并做基本校验，不直接触碰算法与 HALCON。
// ============================================================================
namespace ui {

class DistanceMeasurementDialog : public QDialog {
    Q_OBJECT
public:
    // lineFeatureIds：可选直线特征；circleFeatureIds：可选圆特征
    DistanceMeasurementDialog(const QStringList& lineFeatureIds,
                              const QStringList& circleFeatureIds,
                              QWidget* parent = nullptr);

    QString name()        const;
    QString measureType() const;   // CircleCenterDistance / LineToCircleCenter
    QString feature1()    const;   // 圆心距：圆1；线圆心距：直线
    QString feature2()    const;   // 圆心距：圆2；线圆心距：圆
    double  nominal()     const;
    double  upperTol()    const;
    double  lowerTol()    const;
    QString unit()        const;
    void setItem(const domain::MeasurementItem& item);

private slots:
    void onTypeChanged();
    void onAccept();

private:
    QStringList lineFeatureIds_;
    QStringList circleFeatureIds_;

    QLineEdit*      nameEdit_ = nullptr;
    QComboBox*      type_     = nullptr;
    QLabel*         feat1Label_ = nullptr;
    QLabel*         feat2Label_ = nullptr;
    QComboBox*      feature1_ = nullptr;
    QComboBox*      feature2_ = nullptr;
    QDoubleSpinBox* nominal_  = nullptr;
    QDoubleSpinBox* upperTol_ = nullptr;
    QDoubleSpinBox* lowerTol_ = nullptr;
    QComboBox*      unit_     = nullptr;
};

} // namespace ui
