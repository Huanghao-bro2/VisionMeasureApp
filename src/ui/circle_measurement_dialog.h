#pragma once
#include <QDialog>
#include <QString>
#include <QStringList>
#include "domain/measurement_types.h"

class QLineEdit;
class QComboBox;
class QDoubleSpinBox;

// ============================================================================
// circle_measurement_dialog.h —— 圆半径/直径测量项配置对话框（设计文档 22 / V0.3）
// 从已有圆特征中选一个，选择测量类型（半径/直径），配置名称/标称值/上下公差/单位。
// 对话框只收集参数并做基本校验，不直接触碰算法与 HALCON。
// ============================================================================
namespace ui {

class CircleMeasurementDialog : public QDialog {
    Q_OBJECT
public:
    // featureIds：当前可选的圆特征 ID 列表（由找圆工具输出特征汇总）
    explicit CircleMeasurementDialog(const QStringList& featureIds, QWidget* parent = nullptr);

    QString name()        const;
    QString measureType() const;   // 返回 constants::measure_type::CircleRadius / CircleDiameter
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
    QComboBox*      type_     = nullptr;
    QComboBox*      feature_  = nullptr;
    QDoubleSpinBox* nominal_  = nullptr;
    QDoubleSpinBox* upperTol_ = nullptr;
    QDoubleSpinBox* lowerTol_ = nullptr;
    QComboBox*      unit_     = nullptr;
};

} // namespace ui
