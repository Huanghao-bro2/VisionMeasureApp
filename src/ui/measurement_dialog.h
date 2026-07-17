#pragma once
#include <QDialog>
#include <QString>
#include <QStringList>
#include "domain/measurement_types.h"

class QLineEdit;
class QComboBox;
class QDoubleSpinBox;

// ============================================================================
// measurement_dialog.h —— 两线测量项配置对话框（设计文档 22 / V0.2）
// 从已有直线特征中选两条，配置名称/标称值/上下公差/单位，构造测量项。
// 默认用于线线距离；angleMode=true 时用于两线夹角（单位为角度 °）。
// 对话框只收集参数并做基本校验，不直接触碰算法与 HALCON。
// ============================================================================
namespace ui {

class MeasurementDialog : public QDialog {
    Q_OBJECT
public:
    // featureIds：当前可选的直线特征 ID 列表（由各工具输出特征汇总）
    // angleMode：true 时按“两线夹角”配置（标题/默认名/单位为 °）
    explicit MeasurementDialog(const QStringList& featureIds,
                               QWidget* parent = nullptr,
                               bool angleMode = false);

    QString name()     const;
    QString feature1() const;
    QString feature2() const;
    double  nominal()  const;
    double  upperTol() const;
    double  lowerTol() const;
    QString unit()     const;
    void setItem(const domain::MeasurementItem& item);

private slots:
    void onAccept();

private:
    QLineEdit*      nameEdit_    = nullptr;
    QComboBox*      feature1_    = nullptr;
    QComboBox*      feature2_    = nullptr;
    QDoubleSpinBox* nominal_     = nullptr;
    QDoubleSpinBox* upperTol_    = nullptr;
    QDoubleSpinBox* lowerTol_    = nullptr;
    QComboBox*      unit_        = nullptr;
};

} // namespace ui
