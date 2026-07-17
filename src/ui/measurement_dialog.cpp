#include "measurement_dialog.h"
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

MeasurementDialog::MeasurementDialog(const QStringList& featureIds, QWidget* parent, bool angleMode)
    : QDialog(parent) {
    setWindowTitle(angleMode ? "添加两线夹角测量" : "添加线线距离测量");
    setModal(true);

    nameEdit_ = new QLineEdit(this);
    nameEdit_->setText(angleMode ? "两线夹角" : "线线距离");

    feature1_ = new QComboBox(this);
    feature2_ = new QComboBox(this);
    feature1_->addItems(featureIds);
    feature2_->addItems(featureIds);
    // 默认选不同的两条：第二条指向下一个特征
    if (featureIds.size() >= 2) feature2_->setCurrentIndex(1);

    nominal_ = new QDoubleSpinBox(this);
    nominal_->setRange(-1.0e6, 1.0e6);
    nominal_->setDecimals(3);
    nominal_->setValue(angleMode ? 90.0 : 0.0);

    upperTol_ = new QDoubleSpinBox(this);
    upperTol_->setRange(-1.0e6, 1.0e6);
    upperTol_->setDecimals(3);
    upperTol_->setValue(1.0);

    lowerTol_ = new QDoubleSpinBox(this);
    lowerTol_->setRange(-1.0e6, 1.0e6);
    lowerTol_->setDecimals(3);
    lowerTol_->setValue(-1.0);

    unit_ = new QComboBox(this);
    if (angleMode) {
        unit_->addItem(QString::fromUtf8(constants::unit::Deg));
    } else {
        unit_->addItem(QString::fromLatin1(constants::unit::Px));
        unit_->addItem(QString::fromLatin1(constants::unit::Mm));
    }

    auto* form = new QFormLayout;
    form->addRow("测量名称", nameEdit_);
    form->addRow("直线特征 1", feature1_);
    form->addRow("直线特征 2", feature2_);
    form->addRow("标称值", nominal_);
    form->addRow("上公差", upperTol_);
    form->addRow("下公差", lowerTol_);
    form->addRow("单位", unit_);

    auto* hint = new QLabel(
        "合格区间 = [标称值 + 下公差, 标称值 + 上公差]；测量值在区间内判 OK，否则 NG。", this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#666;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &MeasurementDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(buttons);
}

void MeasurementDialog::onAccept() {
    if (nameEdit_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入测量名称。");
        return;
    }
    if (feature1_->currentText() == feature2_->currentText()) {
        QMessageBox::warning(this, "提示", "请选择两条不同的直线特征。");
        return;
    }
    if (upperTol_->value() < lowerTol_->value()) {
        QMessageBox::warning(this, "提示", "上公差不能小于下公差。");
        return;
    }
    accept();
}

QString MeasurementDialog::name()     const { return nameEdit_->text().trimmed(); }
QString MeasurementDialog::feature1() const { return feature1_->currentText(); }
QString MeasurementDialog::feature2() const { return feature2_->currentText(); }
double  MeasurementDialog::nominal()  const { return nominal_->value(); }
double  MeasurementDialog::upperTol() const { return upperTol_->value(); }
double  MeasurementDialog::lowerTol() const { return lowerTol_->value(); }
QString MeasurementDialog::unit()     const { return unit_->currentText(); }

void MeasurementDialog::setItem(const domain::MeasurementItem& item) {
    setWindowTitle("编辑测量项");
    nameEdit_->setText(QString::fromStdString(item.measurementName));
    if (item.inputFeatureIds.size() >= 2) {
        feature1_->setCurrentText(QString::fromStdString(item.inputFeatureIds[0]));
        feature2_->setCurrentText(QString::fromStdString(item.inputFeatureIds[1]));
    }
    nominal_->setValue(item.nominalValue);
    upperTol_->setValue(item.upperTolerance);
    lowerTol_->setValue(item.lowerTolerance);
    unit_->setCurrentText(QString::fromStdString(item.unit));
}

} // namespace ui
