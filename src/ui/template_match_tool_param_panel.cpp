#include "template_match_tool_param_panel.h"
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QSignalBlocker>
#include <QFileInfo>
#include <cmath>

namespace ui {
namespace { constexpr double kDegPerRad = 57.29577951308232; }

TemplateMatchToolParamPanel::TemplateMatchToolParamPanel(QWidget* parent) : QWidget(parent) {
    nameEdit_ = new QLineEdit;
    angleStartDeg_ = new QDoubleSpinBox; angleStartDeg_->setRange(-180.0, 180.0); angleStartDeg_->setDecimals(1);
    angleExtentDeg_ = new QDoubleSpinBox; angleExtentDeg_->setRange(0.0, 360.0); angleExtentDeg_->setDecimals(1);
    minScore_ = new QDoubleSpinBox; minScore_->setRange(0.0, 1.0); minScore_->setSingleStep(0.05); minScore_->setDecimals(2);
    numLevels_ = new QSpinBox; numLevels_->setRange(0, 10); numLevels_->setSpecialValueText("自动");
    metric_ = new QComboBox;
    metric_->addItem("严格极性（亮暗一致）", "use_polarity");
    metric_->addItem("忽略全局极性", "ignore_global_polarity");
    minContrast_ = new QSpinBox; minContrast_->setRange(0, 255); minContrast_->setSpecialValueText("自动");
    greediness_ = new QDoubleSpinBox; greediness_->setRange(0.0, 1.0); greediness_->setSingleStep(0.05); greediness_->setDecimals(2);
    subPixel_ = new QComboBox;
    subPixel_->addItem("最小二乘（高精度）", "least_squares");
    subPixel_->addItem("插值", "interpolation");
    subPixel_->addItem("关闭", "none");
    modelStatus_ = new QLabel;
    resultStatus_ = new QLabel;
    resultStatus_->setWordWrap(true);

    auto* info = new QGroupBox("工具"); auto* infoForm = new QFormLayout(info);
    infoForm->addRow("名称", nameEdit_);
    auto* match = new QGroupBox("匹配参数"); auto* matchForm = new QFormLayout(match);
    matchForm->addRow("起始角度 (°)", angleStartDeg_);
    matchForm->addRow("搜索范围 (°)", angleExtentDeg_);
    matchForm->addRow("最小匹配分数", minScore_);
    matchForm->addRow("贪婪度", greediness_);
    matchForm->addRow("亚像素模式", subPixel_);
    auto* modelBuild = new QGroupBox("建模参数（修改后需重新绘制 ROI）");
    auto* modelBuildForm = new QFormLayout(modelBuild);
    modelBuildForm->addRow("金字塔层数", numLevels_);
    modelBuildForm->addRow("匹配极性", metric_);
    modelBuildForm->addRow("最小对比度", minContrast_);
    auto* model = new QGroupBox("模板状态"); auto* modelForm = new QFormLayout(model);
    modelForm->addRow("模型", modelStatus_);
    modelForm->addRow("最近结果", resultStatus_);

    saveBtn_ = new QPushButton("保存参数"); runBtn_ = new QPushButton("运行本工具"); clearResultsBtn_ = new QPushButton("清除结果");
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(info); layout->addWidget(match); layout->addWidget(modelBuild); layout->addWidget(model);
    layout->addWidget(saveBtn_); layout->addWidget(runBtn_); layout->addWidget(clearResultsBtn_); layout->addStretch();
    connect(saveBtn_, &QPushButton::clicked, this, &TemplateMatchToolParamPanel::saveRequested);
    connect(runBtn_, &QPushButton::clicked, this, &TemplateMatchToolParamPanel::runRequested);
    connect(clearResultsBtn_, &QPushButton::clicked, this, &TemplateMatchToolParamPanel::clearResultsRequested);
    const auto edited = [this] { emit parametersEdited(); };
    connect(nameEdit_, &QLineEdit::editingFinished, this, edited);
    connect(angleStartDeg_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [edited](double) { edited(); });
    connect(angleExtentDeg_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [edited](double) { edited(); });
    connect(minScore_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [edited](double) { edited(); });
    connect(greediness_, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [edited](double) { edited(); });
    connect(numLevels_, QOverload<int>::of(&QSpinBox::valueChanged), this, [edited](int) { edited(); });
    connect(minContrast_, QOverload<int>::of(&QSpinBox::valueChanged), this, [edited](int) { edited(); });
    connect(metric_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [edited](int) { edited(); });
    connect(subPixel_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [edited](int) { edited(); });
    clearPanel();
}

void TemplateMatchToolParamPanel::setToolInfo(const QString& toolId, const QString& name,
                                               const domain::TemplateMatchToolParams& params,
                                               const domain::TemplateMatchResult& result) {
    const QSignalBlocker blocker(this);
    toolId_ = toolId; modelFile_ = QString::fromStdString(params.modelFile);
    nameEdit_->setText(name);
    angleStartDeg_->setValue(params.angleStart * kDegPerRad);
    angleExtentDeg_->setValue(params.angleExtent * kDegPerRad);
    minScore_->setValue(params.minScore);
    greediness_->setValue(params.greediness);
    numLevels_->setValue(params.numLevels);
    minContrast_->setValue(params.minContrast);
    metric_->setCurrentIndex(qMax(0, metric_->findData(QString::fromStdString(params.metric))));
    subPixel_->setCurrentIndex(qMax(0, subPixel_->findData(QString::fromStdString(params.subPixel))));
    modelStatus_->setText(modelFile_.isEmpty() ? "未示教：请点击“绘制ROI”" : QString("已示教：%1").arg(modelFile_));
    resultStatus_->setText(result.success
        ? QString("成功：Row=%1，Col=%2，角度=%3°，分数=%4")
              .arg(result.row, 0, 'f', 2).arg(result.col, 0, 'f', 2)
              .arg(result.angle * kDegPerRad, 0, 'f', 2).arg(result.score, 0, 'f', 3)
        : (result.message.empty() ? "尚未运行" : QString::fromStdString(result.message)));
    setEnabled(true);
}

void TemplateMatchToolParamPanel::clearPanel() {
    toolId_.clear(); modelFile_.clear(); nameEdit_->clear(); modelStatus_->clear(); resultStatus_->clear(); setEnabled(false);
}

QString TemplateMatchToolParamPanel::toolName() const { return nameEdit_->text(); }

domain::TemplateMatchToolParams TemplateMatchToolParamPanel::params() const {
    domain::TemplateMatchToolParams params;
    params.modelFile = modelFile_.toStdString();
    params.angleStart = angleStartDeg_->value() / kDegPerRad;
    params.angleExtent = angleExtentDeg_->value() / kDegPerRad;
    params.minScore = minScore_->value();
    params.greediness = greediness_->value();
    params.numLevels = numLevels_->value();
    params.minContrast = minContrast_->value();
    params.metric = metric_->currentData().toString().toStdString();
    params.subPixel = subPixel_->currentData().toString().toStdString();
    return params;
}

} // namespace ui
