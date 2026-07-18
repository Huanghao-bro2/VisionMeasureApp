#pragma once
#include <QWidget>
#include <QString>
#include "domain/template_match_tool_types.h"

class QLineEdit;
class QDoubleSpinBox;
class QSpinBox;
class QComboBox;
class QLabel;
class QPushButton;

namespace ui {

class TemplateMatchToolParamPanel : public QWidget {
    Q_OBJECT
public:
    explicit TemplateMatchToolParamPanel(QWidget* parent = nullptr);
    void setToolInfo(const QString& toolId, const QString& name,
                     const domain::TemplateMatchToolParams& params,
                     const domain::TemplateMatchResult& result);
    void clearPanel();
    QString toolName() const;
    domain::TemplateMatchToolParams params() const;

signals:
    void parametersEdited();
    void saveRequested();
    void runRequested();
    void clearResultsRequested();

private:
    QString toolId_;
    QString modelFile_;
    QLineEdit* nameEdit_ = nullptr;
    QDoubleSpinBox* angleStartDeg_ = nullptr;
    QDoubleSpinBox* angleExtentDeg_ = nullptr;
    QDoubleSpinBox* minScore_ = nullptr;
    QSpinBox* numLevels_ = nullptr;
    QComboBox* metric_ = nullptr;
    QSpinBox* minContrast_ = nullptr;
    QDoubleSpinBox* greediness_ = nullptr;
    QComboBox* subPixel_ = nullptr;
    QLabel* modelStatus_ = nullptr;
    QLabel* resultStatus_ = nullptr;
    QPushButton* saveBtn_ = nullptr;
    QPushButton* runBtn_ = nullptr;
    QPushButton* clearResultsBtn_ = nullptr;
};

} // namespace ui
