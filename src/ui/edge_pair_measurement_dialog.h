#pragma once
#include <QDialog>
#include <QString>
#include <QStringList>
#include "domain/measurement_types.h"

class QLineEdit;
class QComboBox;
class QDoubleSpinBox;

// ============================================================================
// edge_pair_measurement_dialog.h —— 一对边距离测量项配置对话框（设计文档 §22 V0.5）
// 从已有一对边特征中选一个，配置名称/标称值/上下公差/单位。测量类型固定为
// EdgePairDistance（槽宽/间隙/引脚宽度靠测量名称区分）。对话框只收集参数并做
// 基本校验，不直接触碰算法与 HALCON。
// ============================================================================
namespace ui {

class EdgePairMeasurementDialog : public QDialog {
    Q_OBJECT
public:
    // featureIds：当前可选的一对边特征 ID 列表（由找一对边工具输出特征汇总）
    explicit EdgePairMeasurementDialog(const QStringList& featureIds, QWidget* parent = nullptr);

    QString name()        const;
    QString measureType() const;   // 固定返回 constants::measure_type::EdgePairDistance
    QString feature()     const;
    double  nominal()     const;
    double  upperTol()    const;
    double  lowerTol()    const;
    QString unit()        const;
    void setItem(const domain::MeasurementItem& item);

private slots:
    void onAccept();

private:
    QLineEdit*      nameEdit_ = nullptr;
    QComboBox*      feature_  = nullptr;
    QDoubleSpinBox* nominal_  = nullptr;
    QDoubleSpinBox* upperTol_ = nullptr;
    QDoubleSpinBox* lowerTol_ = nullptr;
    QComboBox*      unit_     = nullptr;
};

} // namespace ui
