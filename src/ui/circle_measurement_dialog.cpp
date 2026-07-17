#include "circle_measurement_dialog.h"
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

CircleMeasurementDialog::CircleMeasurementDialog(const QStringList& featureIds, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("添加圆半径/直径测量");
    setModal(true);

    nameEdit_ = new QLineEdit(this);
    nameEdit_->setText("圆半径");

    type_ = new QComboBox(this);
    // userData 存放测量类型常量字符串，显示文本用中文
    type_->addItem("半径", QString::fromLatin1(constants::measure_type::CircleRadius));
    type_->addItem("直径", QString::fromLatin1(constants::measure_type::CircleDiameter));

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

    // 切换类型时同步默认名称
    connect(type_, &QComboBox::currentTextChanged, this, [this](const QString& text) {
        nameEdit_->setText("圆" + text);
    });

    auto* form = new QFormLayout;
    form->addRow("测量名称", nameEdit_);
    form->addRow("测量类型", type_);
    form->addRow("圆特征", feature_);
    form->addRow("标称值", nominal_);
    form->addRow("上公差", upperTol_);
    form->addRow("下公差", lowerTol_);
    form->addRow("单位", unit_);

    auto* hint = new QLabel(
        "合格区间 = [标称值 + 下公差, 标称值 + 上公差]；测量值在区间内判 OK，否则 NG。", this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#666;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &CircleMeasurementDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(buttons);
}

void CircleMeasurementDialog::onAccept() {
    if (nameEdit_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入测量名称。");
        return;
    }
    if (feature_->currentText().isEmpty()) {
        QMessageBox::warning(this, "提示", "请选择一个圆特征。");
        return;
    }
    if (upperTol_->value() < lowerTol_->value()) {
        QMessageBox::warning(this, "提示", "上公差不能小于下公差。");
        return;
    }
    accept();
}

QString CircleMeasurementDialog::name()        const { return nameEdit_->text().trimmed(); }
QString CircleMeasurementDialog::measureType() const { return type_->currentData().toString(); }
QString CircleMeasurementDialog::feature()     const { return feature_->currentText(); }
double  CircleMeasurementDialog::nominal()     const { return nominal_->value(); }
double  CircleMeasurementDialog::upperTol()    const { return upperTol_->value(); }
double  CircleMeasurementDialog::lowerTol()    const { return lowerTol_->value(); }
QString CircleMeasurementDialog::unit()        const { return unit_->currentText(); }

void CircleMeasurementDialog::setItem(const domain::MeasurementItem& item) {
    setWindowTitle("编辑圆测量项");
    const int typeIndex = type_->findData(QString::fromStdString(item.measurementType));
    if (typeIndex >= 0) type_->setCurrentIndex(typeIndex);
    nameEdit_->setText(QString::fromStdString(item.measurementName));
    if (!item.inputFeatureIds.empty()) feature_->setCurrentText(QString::fromStdString(item.inputFeatureIds[0]));
    nominal_->setValue(item.nominalValue);
    upperTol_->setValue(item.upperTolerance);
    lowerTol_->setValue(item.lowerTolerance);
    unit_->setCurrentText(QString::fromStdString(item.unit));
}

} // namespace ui
