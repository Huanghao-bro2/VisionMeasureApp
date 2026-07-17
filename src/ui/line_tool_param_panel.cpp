#include "line_tool_param_panel.h"
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QSignalBlocker>
#include <algorithm>
#include <cmath>
#include "common/constants.h"

namespace ui {

namespace {
constexpr double kPi = 3.14159265358979323846;
double rad2deg(double r) { return r * 180.0 / kPi; }
double deg2rad(double d) { return d * kPi / 180.0; }

QDoubleSpinBox* makeDouble(double min, double max, double step, int decimals) {
    auto* sb = new QDoubleSpinBox;
    sb->setRange(min, max);
    sb->setSingleStep(step);
    sb->setDecimals(decimals);
    return sb;
}
} // namespace

LineToolParamPanel::LineToolParamPanel(QWidget* parent) : QWidget(parent) {
    nameEdit_ = new QLineEdit;

    roiRow_    = makeDouble(-1e5, 1e5, 1.0, 2);
    roiCol_    = makeDouble(-1e5, 1e5, 1.0, 2);
    roiPhiDeg_ = makeDouble(-180.0, 180.0, 1.0, 2);
    roiLen1_   = makeDouble(1.0, 1e5, 1.0, 2);
    roiLen2_   = makeDouble(1.0, 1e5, 1.0, 2);

    caliperCount_ = new QSpinBox; caliperCount_->setRange(1, 1000); caliperCount_->setValue(50);
    caliperLen_   = makeDouble(1.0, 1e4, 1.0, 2);   caliperLen_->setValue(10.0);
    caliperWid_   = makeDouble(1.0, 1e4, 1.0, 2);   caliperWid_->setValue(10.0);
    sigma_        = makeDouble(0.4, 100.0, 0.1, 2); sigma_->setValue(1.0);
    threshold_    = makeDouble(1.0, 255.0, 1.0, 2); threshold_->setValue(15.0);
    maxFitErr_    = makeDouble(0.1, 1e3, 0.1, 2);   maxFitErr_->setValue(10.0);
    minPts_       = new QSpinBox; minPts_->setRange(2, 10000); minPts_->setValue(10);

    transition_ = new QComboBox;
    // 显示中文，底层值仍为 HALCON 常量字符串（存于 userData）
    transition_->addItem("全部", constants::transition::All);
    transition_->addItem("由暗到亮", constants::transition::Positive);
    transition_->addItem("由亮到暗", constants::transition::Negative);
    select_ = new QComboBox;
    select_->addItem("最强", constants::edge_select::Strongest);
    select_->addItem("第一个", constants::edge_select::First);
    select_->addItem("最后一个", constants::edge_select::Last);
    select_->addItem("全部", constants::edge_select::All);

    // 布局：工具信息 + ROI + 卡尺参数
    auto* infoBox = new QGroupBox("工具");
    auto* infoForm = new QFormLayout(infoBox);
    infoForm->addRow("名称", nameEdit_);

    auto* roiBox = new QGroupBox("ROI（旋转矩形）");
    auto* roiForm = new QFormLayout(roiBox);
    roiForm->addRow("中心 Row", roiRow_);
    roiForm->addRow("中心 Col", roiCol_);
    roiForm->addRow("角度 Phi(°)", roiPhiDeg_);
    roiForm->addRow("半长 Length1", roiLen1_);
    roiForm->addRow("半宽 Length2", roiLen2_);

    auto* calBox = new QGroupBox("卡尺参数");
    auto* calForm = new QFormLayout(calBox);
    calForm->addRow("卡尺数量", caliperCount_);
    calForm->addRow("搜索长度", caliperLen_);
    calForm->addRow("卡尺宽度", caliperWid_);
    calForm->addRow("Sigma", sigma_);
    calForm->addRow("阈值", threshold_);
    calForm->addRow("边缘极性", transition_);
    calForm->addRow("边缘选择", select_);
    calForm->addRow("最大拟合误差", maxFitErr_);
    calForm->addRow("最少边缘点", minPts_);

    saveBtn_  = new QPushButton("保存参数");
    runBtn_   = new QPushButton("运行本工具");
    clearResultsBtn_ = new QPushButton("清除结果");

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(infoBox);
    layout->addWidget(roiBox);
    layout->addWidget(calBox);
    layout->addWidget(saveBtn_);
    layout->addWidget(runBtn_);
    layout->addWidget(clearResultsBtn_);
    layout->addStretch();

    connect(saveBtn_, &QPushButton::clicked, this, &LineToolParamPanel::saveRequested);
    connect(runBtn_,   &QPushButton::clicked, this, &LineToolParamPanel::runRequested);
    connect(clearResultsBtn_, &QPushButton::clicked, this,
            &LineToolParamPanel::clearResultsRequested);

    const auto edited = [this] { emit parametersEdited(); };
    connect(nameEdit_, &QLineEdit::editingFinished, this, edited);
    for (auto* box : {roiRow_, roiCol_, roiPhiDeg_, roiLen1_, roiLen2_, caliperLen_,
                      caliperWid_, sigma_, threshold_, maxFitErr_})
        connect(box, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this,
                [edited](double) { edited(); });
    for (auto* box : {caliperCount_, minPts_})
        connect(box, QOverload<int>::of(&QSpinBox::valueChanged), this,
                [edited](int) { edited(); });
    connect(transition_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [edited](int) { edited(); });
    connect(select_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [edited](int) { edited(); });

    clearPanel();
}

void LineToolParamPanel::setToolInfo(const QString& toolId, const QString& name,
                                     const domain::LineToolParams& p) {
    const QSignalBlocker blocker(this);
    toolId_ = toolId;
    nameEdit_->setText(name);
    roiRow_->setValue(p.roi.centerRow);
    roiCol_->setValue(p.roi.centerCol);
    roiPhiDeg_->setValue(rad2deg(p.roi.phi));
    roiLen1_->setValue(p.roi.length1);
    roiLen2_->setValue(p.roi.length2);
    caliperCount_->setValue(p.caliperCount);
    caliperLen_->setValue(p.caliperLength);
    caliperWid_->setValue(p.caliperWidth);
    sigma_->setValue(p.sigma);
    threshold_->setValue(p.threshold);
    transition_->setCurrentIndex(
        std::max(0, transition_->findData(QString::fromStdString(p.transition))));
    select_->setCurrentIndex(
        std::max(0, select_->findData(QString::fromStdString(p.select))));
    maxFitErr_->setValue(p.maxFitError);
    minPts_->setValue(p.minEdgePointCount);
    setEnabled(true);
}

void LineToolParamPanel::clearPanel() {
    toolId_.clear();
    nameEdit_->clear();
    setEnabled(false);
}

QString LineToolParamPanel::toolName() const {
    return nameEdit_->text();
}

domain::LineToolParams LineToolParamPanel::params() const {
    domain::LineToolParams p;
    p.roi.centerRow = roiRow_->value();
    p.roi.centerCol = roiCol_->value();
    p.roi.phi       = deg2rad(roiPhiDeg_->value());
    p.roi.length1   = roiLen1_->value();
    p.roi.length2   = roiLen2_->value();
    p.roi.isValid   = true;
    p.caliperCount     = caliperCount_->value();
    p.caliperLength    = caliperLen_->value();
    p.caliperWidth     = caliperWid_->value();
    p.sigma            = sigma_->value();
    p.threshold        = threshold_->value();
    p.transition       = transition_->currentData().toString().toStdString();
    p.select           = select_->currentData().toString().toStdString();
    p.maxFitError      = maxFitErr_->value();
    p.minEdgePointCount = minPts_->value();
    return p;
}

} // namespace ui
