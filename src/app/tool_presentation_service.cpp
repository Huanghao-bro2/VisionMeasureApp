#include "tool_presentation_service.h"
#include "tools/i_vision_tool.h"
#include "tools/line_measure_tool.h"
#include "tools/circle_measure_tool.h"
#include "tools/edge_pair_measure_tool.h"
#include "tools/template_match_tool.h"
#include "ui/image_view_widget.h"
#include "ui/result_table_widget.h"
#include "domain/roi_transform.h"
#include <algorithm>

namespace app {

void ToolPresentationService::showRoiAndScan(const tools::IVisionTool* tool,
                                              ui::ImageViewWidget& view) const {
    if (const auto* line = dynamic_cast<const tools::LineMeasureTool*>(tool)) {
        view.addRoi(line->params().roi);
    } else if (const auto* circle = dynamic_cast<const tools::CircleMeasureTool*>(tool)) {
        view.addCircleRoi(circle->params().roi);
    } else if (const auto* edge = dynamic_cast<const tools::EdgePairMeasureTool*>(tool)) {
        view.addRoi(edge->params().roi);
    } else if (const auto* templ = dynamic_cast<const tools::TemplateMatchTool*>(tool)) {
        view.addRoi(templ->params().roi);
    }
    showScan(tool, view);
}

void ToolPresentationService::showScan(const tools::IVisionTool* tool,
                                       ui::ImageViewWidget& view) const {
    if (const auto* line = dynamic_cast<const tools::LineMeasureTool*>(tool)) {
        view.setLinearScanArrow(line->params().roi);
    } else if (const auto* circle = dynamic_cast<const tools::CircleMeasureTool*>(tool)) {
        view.setRadialScanArrow(circle->params().roi);
    } else if (const auto* edge = dynamic_cast<const tools::EdgePairMeasureTool*>(tool)) {
        view.setLinearScanArrow(edge->params().roi);
    } else {
        view.clearScanArrow();
    }
}

ToolPresentationResult ToolPresentationService::present(const tools::IVisionTool& tool,
                                                         ui::ImageViewWidget* imageView,
                                                         ui::ResultTableWidget* resultTable,
                                                         bool clearOverlays) const {
    if (imageView && clearOverlays) imageView->clearOverlays();
    ToolPresentationResult out;
    out.handled = true;
    const QString id = QString::fromStdString(tool.id());
    const QString name = QString::fromStdString(tool.name());
    if (const auto* line = dynamic_cast<const tools::LineMeasureTool*>(&tool)) {
        const auto& result = line->lastResult(); out.success = result.success;
        out.statusMessage = result.success ? "找线成功：" + id : "找线失败：" + QString::fromStdString(result.message);
        if (resultTable) resultTable->upsertToolResult(id, name, result);
        if (imageView) { imageView->addRoi(line->runtimeRoi()); imageView->addLineResult(result); }
    } else if (const auto* circle = dynamic_cast<const tools::CircleMeasureTool*>(&tool)) {
        const auto& result = circle->lastResult(); out.success = result.success;
        out.statusMessage = result.success ? "找圆成功：" + id : "找圆失败：" + QString::fromStdString(result.message);
        if (resultTable) resultTable->upsertToolResult(id, name, result.success, static_cast<int>(result.edgePoints.size()), result.fittedCircle.fitError, QString::fromStdString(result.message));
        if (imageView) { imageView->addCircleRoi(circle->runtimeRoi()); imageView->addCircleResult(result); }
    } else if (const auto* edge = dynamic_cast<const tools::EdgePairMeasureTool*>(&tool)) {
        const auto& result = edge->lastResult(); out.success = result.success;
        out.statusMessage = result.success ? "找一对边成功：" + id : "找一对边失败：" + QString::fromStdString(result.message);
        if (resultTable) resultTable->upsertToolResult(id, name, result.success, static_cast<int>(result.edgePoints1.size() + result.edgePoints2.size()), (std::max)(result.result.line1.fitError, result.result.line2.fitError), QString::fromStdString(result.message));
        if (imageView) { imageView->addRoi(edge->runtimeRoi()); imageView->addEdgePairResult(result); }
    } else if (const auto* templ = dynamic_cast<const tools::TemplateMatchTool*>(&tool)) {
        const auto& result = templ->lastResult(); out.success = result.success;
        out.statusMessage = result.success ? QString("模板定位成功：%1，分数 %2").arg(id).arg(result.score, 0, 'f', 3)
                                           : "模板定位失败：" + QString::fromStdString(result.message);
        if (resultTable) resultTable->upsertToolResult(id, name, result.success, 0, 0.0, QString::fromStdString(result.message));
        if (imageView && result.success) {
            const auto& taughtRoi = templ->params().roi;
            const tools::RoiTransform transform{true,
                                                 taughtRoi.centerRow, taughtRoi.centerCol,
                                                 result.row, result.col, result.angle};
            imageView->addTemplateMatchRoi(domain::transformedRoi(taughtRoi, transform));
            imageView->addTemplateMatchResult(result);
        }
    } else { out.handled = false; }
    return out;
}

} // namespace app
