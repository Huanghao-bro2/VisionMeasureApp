#include "distance_measurement_dialog.h"
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QMessageBox>
#include "common/constants.h"

namespace ui {

DistanceMeasurementDialog::DistanceMeasurementDialog(const QStringList& lineFeatureIds,
                                                     const QStringList& circleFeatureIds,
                                                     QWidget* parent)
    : QDialog(parent), lineFeatureIds_(lineFeatureIds), circleFeatureIds_(circleFeatureIds) {
    setWindowTitle("添加距离测量");
    setModal(true);

    nameEdit_ = new QLineEdit(this);
    nameEdit_->setText("圆心距");

    type_ = new QComboBox(this);
    // userData 存放测量类型常量字符串，显示文本用中文
    type_->addItem("圆心距（圆 → 圆）",
                   QString::fromLatin1(constants::measure_type::CircleCenterDist));
    type_->addItem("线到圆心距离（线 → 圆）",
                   QString::fromLatin1(constants::measure_type::LineToCircleCenter));

    feature1_ = new QComboBox(this);
    feature2_ = new QComboBox(this);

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

    feat1Label_ = new QLabel(this);
    feat2Label_ = new QLabel(this);

    auto* form = new QFormLayout;
    form->addRow("测量名称", nameEdit_);
    form->addRow("测量类型", type_);
    form->addRow(feat1Label_, feature1_);
    form->addRow(feat2Label_, feature2_);
    form->addRow("标称值", nominal_);
    form->addRow("上公差", upperTol_);
    form->addRow("下公差", lowerTol_);
    form->addRow("单位", unit_);

    auto* hint = new QLabel(
        "合格区间 = [标称值 + 下公差, 标称值 + 上公差]；测量值在区间内判 OK，否则 NG。", this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color:#666;");

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &DistanceMeasurementDialog::onAccept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    connect(type_, &QComboBox::currentIndexChanged, this, &DistanceMeasurementDialog::onTypeChanged);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(buttons);

    onTypeChanged();   // 初始化特征下拉与标签
}

void DistanceMeasurementDialog::onTypeChanged() {
    const QString type = type_->currentData().toString();
    feature1_->clear();
    feature2_->clear();

    if (type == QString::fromLatin1(constants::measure_type::CircleCenterDist)) {
        // 圆心距：两个圆特征
        feat1Label_->setText("圆特征 1");
        feat2Label_->setText("圆特征 2");
        feature1_->addItems(circleFeatureIds_);
        feature2_->addItems(circleFeatureIds_);
        if (circleFeatureIds_.size() >= 2) feature2_->setCurrentIndex(1);
        nameEdit_->setText("圆心距");
    } else {
        // 线到圆心：一条直线 + 一个圆
        feat1Label_->setText("直线特征");
        feat2Label_->setText("圆特征");
        feature1_->addItems(lineFeatureIds_);
        feature2_->addItems(circleFeatureIds_);
        nameEdit_->setText("线到圆心距离");
    }
}

void DistanceMeasurementDialog::onAccept() {
    if (nameEdit_->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入测量名称。");
        return;
    }
    if (feature1_->currentText().isEmpty() || feature2_->currentText().isEmpty()) {
        QMessageBox::warning(this, "提示", "请选择两个输入特征。");
        return;
    }
    // 圆心距要求两个不同的圆特征
    if (measureType() == QString::fromLatin1(constants::measure_type::CircleCenterDist) &&
        feature1_->currentText() == feature2_->currentText()) {
        QMessageBox::warning(this, "提示", "圆心距请选择两个不同的圆特征。");
        return;
    }
    if (upperTol_->value() < lowerTol_->value()) {
        QMessageBox::warning(this, "提示", "上公差不能小于下公差。");
        return;
    }
    accept();
}

QString DistanceMeasurementDialog::name()        const { return nameEdit_->text().trimmed(); }
QString DistanceMeasurementDialog::measureType() const { return type_->currentData().toString(); }
QString DistanceMeasurementDialog::feature1()    const { return feature1_->currentText(); }
QString DistanceMeasurementDialog::feature2()    const { return feature2_->currentText(); }
double  DistanceMeasurementDialog::nominal()     const { return nominal_->value(); }
double  DistanceMeasurementDialog::upperTol()    const { return upperTol_->value(); }
double  DistanceMeasurementDialog::lowerTol()    const { return lowerTol_->value(); }
QString DistanceMeasurementDialog::unit()        const { return unit_->currentText(); }

void DistanceMeasurementDialog::setItem(const domain::MeasurementItem& item) {
    setWindowTitle("编辑距离测量项");
    const int typeIndex = type_->findData(QString::fromStdString(item.measurementType));
    if (typeIndex >= 0) type_->setCurrentIndex(typeIndex);
    if (item.inputFeatureIds.size() >= 2) {
        feature1_->setCurrentText(QString::fromStdString(item.inputFeatureIds[0]));
        feature2_->setCurrentText(QString::fromStdString(item.inputFeatureIds[1]));
    }
    nameEdit_->setText(QString::fromStdString(item.measurementName));
    nominal_->setValue(item.nominalValue);
    upperTol_->setValue(item.upperTolerance);
    lowerTol_->setValue(item.lowerTolerance);
    unit_->setCurrentText(QString::fromStdString(item.unit));
}

} // namespace ui
