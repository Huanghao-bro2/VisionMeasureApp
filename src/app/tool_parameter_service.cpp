#include "tool_parameter_service.h"
#include "tools/i_vision_tool.h"
#include "tools/line_measure_tool.h"
#include "tools/circle_measure_tool.h"
#include "tools/edge_pair_measure_tool.h"
#include "tools/template_match_tool.h"
#include "ui/line_tool_param_panel.h"
#include "ui/circle_tool_param_panel.h"
#include "ui/edge_pair_tool_param_panel.h"
#include "ui/template_match_tool_param_panel.h"
#include <QStackedWidget>

namespace app {

bool ToolParameterService::load(const QString& toolId, const tools::IVisionTool& tool,
                                ui::LineToolParamPanel* linePanel,
                                ui::CircleToolParamPanel* circlePanel,
                                ui::EdgePairToolParamPanel* edgePairPanel,
                                ui::TemplateMatchToolParamPanel* templatePanel,
                                QStackedWidget* stack) const {
    if (const auto* line = dynamic_cast<const tools::LineMeasureTool*>(&tool)) {
        if (linePanel) linePanel->setToolInfo(toolId, QString::fromStdString(line->name()), line->params());
        if (stack && linePanel) stack->setCurrentWidget(linePanel);
    } else if (const auto* circle = dynamic_cast<const tools::CircleMeasureTool*>(&tool)) {
        if (circlePanel) circlePanel->setToolInfo(toolId, QString::fromStdString(circle->name()), circle->params());
        if (stack && circlePanel) stack->setCurrentWidget(circlePanel);
    } else if (const auto* edge = dynamic_cast<const tools::EdgePairMeasureTool*>(&tool)) {
        if (edgePairPanel) edgePairPanel->setToolInfo(toolId, QString::fromStdString(edge->name()), edge->params());
        if (stack && edgePairPanel) stack->setCurrentWidget(edgePairPanel);
    } else if (const auto* templ = dynamic_cast<const tools::TemplateMatchTool*>(&tool)) {
        if (templatePanel) templatePanel->setToolInfo(toolId, QString::fromStdString(templ->name()), templ->params(), templ->lastResult());
        if (stack && templatePanel) stack->setCurrentWidget(templatePanel);
    } else {
        return false;
    }
    return true;
}

bool ToolParameterService::apply(tools::IVisionTool& tool,
                                 ui::LineToolParamPanel* linePanel,
                                 ui::CircleToolParamPanel* circlePanel,
                                 ui::EdgePairToolParamPanel* edgePairPanel,
                                 ui::TemplateMatchToolParamPanel* templatePanel) const {
    if (auto* line = dynamic_cast<tools::LineMeasureTool*>(&tool)) {
        if (!linePanel) return false;
        line->setName(linePanel->toolName().toStdString());
        line->setParams(linePanel->params());
    } else if (auto* circle = dynamic_cast<tools::CircleMeasureTool*>(&tool)) {
        if (!circlePanel) return false;
        circle->setName(circlePanel->toolName().toStdString());
        circle->setParams(circlePanel->params());
    } else if (auto* edge = dynamic_cast<tools::EdgePairMeasureTool*>(&tool)) {
        if (!edgePairPanel) return false;
        edge->setName(edgePairPanel->toolName().toStdString());
        edge->setParams(edgePairPanel->params());
    } else if (auto* templ = dynamic_cast<tools::TemplateMatchTool*>(&tool)) {
        if (!templatePanel) return false;
        auto params = templatePanel->params();
        params.roi = templ->params().roi; // ROI 仅通过“绘制ROI”示教修改
        templ->setName(templatePanel->toolName().toStdString());
        templ->setParams(params);
    } else {
        return false;
    }
    return true;
}

} // namespace app
