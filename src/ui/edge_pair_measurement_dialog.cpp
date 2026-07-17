#include "edge_pair_measurement_dialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QMessageBox>
#include "common/constants.h"

namespace ui {

EdgePairMeasurementDialog::EdgePairMeasurementDialog(const QStringList& featureIds, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("添加一对边距离测量");
    setModal(true);

    nameEdit_ = new QLineEdit(this);
    nameEdit_->setText("槽宽");

    feature_ = new QComboBox(this);
    feature_->addItems(featureIds);

    nominal_ = new QDoubleSpinBox(this);
    nominal_->setRange(-1.0e6, 1.0e6);
    nominal_->setDecimals(3);
    nominal_->setValue(0.0);

    upperTol_ = new QDoubleSpinBox(this);
    upperTol_->setRange(-1.0e6, 1.0e6);
    upperTol_->setDecimals(3);
    upperTol_->setValue(1.0);

    lowerTol_ = new QDoubleSpinBox(this);
    lowerTol_->setRange(-1.0e6, 1.0e6);
    lowerTol_->setDecimals(3);
    lowerTol_->setValue(-1.0);

    unit_ = new QComboBox(this);
    unit_->addItem(QString::fromLatin1(constants::unit::Px));
    unit_->addItem(QString::fromLatin1(constants::unit::Mm));

    auto* form = new QFormLayout;
    form->addRow("测量名称", nameEdit_);
    form->addRow("一对边特征", feature_);
    form->addRow("标称值", nominal_);
    form->addRow("上公差", upperTol_);
    form->addRow("下公差", lowerTol_);
    form->addRow("单位", unit_);

    auto* hint = new QLabel(
        "测量类型为“一对边距离”（可用于槽宽/间隙/引脚宽度，靠名称区分）。\n"
        "合格区间 = [标称值 + 下公差, 标称值 + 上公差]；测量值在区间内判 OK，否则 NG。", this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#666;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &EdgePairMeasurementDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(buttons);
}

void EdgePairMeasurementDialog::onAccept() {
    if (nameEdit_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入测量名称。");
        return;
    }
    if (feature_->currentText().isEmpty()) {
        QMessageBox::warning(this, "提示", "请选择一个一对边特征。");
        return;
    }
    if (upperTol_->value() < lowerTol_->value()) {
        QMessageBox::warning(this, "提示", "上公差不能小于下公差。");
        return;
    }
    accept();
}

QString EdgePairMeasurementDialog::name()        const { return nameEdit_->text().trimmed(); }
QString EdgePairMeasurementDialog::measureType() const {
    return QString::fromLatin1(constants::measure_type::EdgePairDistance);
}
QString EdgePairMeasurementDialog::feature()     const { return feature_->currentText(); }
double  EdgePairMeasurementDialog::nominal()     const { return nominal_->value(); }
double  EdgePairMeasurementDialog::upperTol()    const { return upperTol_->value(); }
double  EdgePairMeasurementDialog::lowerTol()    const { return lowerTol_->value(); }
QString EdgePairMeasurementDialog::unit()        const { return unit_->currentText(); }

void EdgePairMeasurementDialog::setItem(const domain::MeasurementItem& item) {
    setWindowTitle("编辑一对边距离测量项");
    nameEdit_->setText(QString::fromStdString(item.measurementName));
    if (!item.inputFeatureIds.empty()) feature_->setCurrentText(QString::fromStdString(item.inputFeatureIds[0]));
    nominal_->setValue(item.nominalValue);
    upperTol_->setValue(item.upperTolerance);
    lowerTol_->setValue(item.lowerTolerance);
    unit_->setCurrentText(QString::fromStdString(item.unit));
}

} // namespace ui
