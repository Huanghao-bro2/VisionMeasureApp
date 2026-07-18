#include "vision_controller.h"
#include "ui/image_view_widget.h"
#include "ui/tool_tree_widget.h"
#include "ui/line_tool_param_panel.h"
#include "ui/circle_tool_param_panel.h"
#include "ui/edge_pair_tool_param_panel.h"
#include "ui/template_match_tool_param_panel.h"
#include "ui/result_table_widget.h"
#include "tools/line_measure_tool.h"
#include "tools/circle_measure_tool.h"
#include "tools/edge_pair_measure_tool.h"
#include "tools/template_match_tool.h"
#include "common/app_logger.h"
#include "common/constants.h"
#include <QStackedWidget>
#include <QDir>
#include <QInputDialog>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

namespace app {

VisionController::VisionController(QObject* parent) : QObject(parent) {
    connect(&runAllWatcher_, &QFutureWatcher<manager::ToolExecutionResult>::finished, this, [this] {
        const auto result = runAllWatcher_.result();
        running_ = false;
        presentRunAllResult(result);
        emit busyChanged(false);
    });
}

VisionController::~VisionController() {
    if (runAllWatcher_.isRunning()) {
        if (cancelRunToken_) cancelRunToken_->store(true);
        runAllWatcher_.waitForFinished();
    }
}

void VisionController::setViews(ui::ImageViewWidget* imageView,
                                ui::ToolTreeWidget* toolTree,
                                ui::LineToolParamPanel* paramPanel,
                                ui::CircleToolParamPanel* circlePanel,
                                ui::EdgePairToolParamPanel* edgePairPanel,
                                ui::TemplateMatchToolParamPanel* templatePanel,
                                QStackedWidget* paramStack,
                                ui::ResultTableWidget* resultTable) {
    imageView_    = imageView;
    toolTree_     = toolTree;
    paramPanel_   = paramPanel;
    circlePanel_  = circlePanel;
    edgePairPanel_ = edgePairPanel;
    templatePanel_ = templatePanel;
    paramStack_   = paramStack;
    resultTable_  = resultTable;
}

tools::ToolContext VisionController::makeContext() {
    tools::ToolContext ctx;
    ctx.imageManager   = &image_;
    ctx.featureManager = &features_;
    ctx.projectDir = project_.projectDir().toStdString();
    return ctx;
}

void VisionController::markProjectModified() {
    project_.setModified(true);
    emit projectChanged();
}

QStringList VisionController::currentProjectValidationIssues() const {
    domain::ProjectConfig config = project_.config();
    config.toolConfigs = tools_.exportConfigs();
    config.measurementItems = measures_.items();
    return manager::ProjectValidator::validate(config);
}

void VisionController::resetRuntime() {
    features_.clear();
    ranToolIds_.clear();
    image_.clear();
    currentToolId_.clear();
    if (imageView_)   imageView_->clearView();
    if (resultTable_) resultTable_->clearAll();
    if (paramPanel_)  paramPanel_->clearPanel();
    if (circlePanel_) circlePanel_->clearPanel();
    if (edgePairPanel_) edgePairPanel_->clearPanel();
    if (templatePanel_) templatePanel_->clearPanel();
}

void VisionController::refreshTree() {
    if (!toolTree_) return;
    std::vector<ui::ToolTreeWidget::Entry> toolEntries;
    for (const auto& t : tools_.all())
        toolEntries.emplace_back(QString::fromStdString(t->id()), QString::fromStdString(t->name()));
    std::vector<ui::ToolTreeWidget::Entry> measureEntries;
    for (const auto& m : measures_.items())
        measureEntries.emplace_back(QString::fromStdString(m.measurementId),
                                    QString::fromStdString(m.measurementName));
    toolTree_->setContent(toolEntries, measureEntries);
}

QStringList VisionController::availableFeatureIds() const {
    QStringList ids;
    for (const auto& t : tools_.all()) {
        const QString fid = QString::fromStdString(t->outputFeatureId());
        if (!fid.isEmpty() && !ids.contains(fid))
            ids << fid;
    }
    return ids;
}

QStringList VisionController::availableLineFeatureIds() const {
    QStringList ids;
    for (const auto& t : tools_.all()) {
        if (t->type() != constants::tool_type::LineMeasure) continue;
        const QString fid = QString::fromStdString(t->outputFeatureId());
        if (!fid.isEmpty() && !ids.contains(fid))
            ids << fid;
    }
    return ids;
}

QStringList VisionController::availableCircleFeatureIds() const {
    QStringList ids;
    for (const auto& t : tools_.all()) {
        if (t->type() != constants::tool_type::CircleMeasure) continue;
        const QString fid = QString::fromStdString(t->outputFeatureId());
        if (!fid.isEmpty() && !ids.contains(fid))
            ids << fid;
    }
    return ids;
}

QStringList VisionController::availableEdgePairFeatureIds() const {
    QStringList ids;
    for (const auto& t : tools_.all()) {
        if (t->type() != constants::tool_type::EdgePairMeasure) continue;
        const QString fid = QString::fromStdString(t->outputFeatureId());
        if (!fid.isEmpty() && !ids.contains(fid))
            ids << fid;
    }
    return ids;
}

// 在图像视图上显示指定工具的 ROI（按类型分派），并刷新
void VisionController::showToolRoi(const std::string& toolId) {
    if (!imageView_) return;
    imageView_->clearOverlays();
    toolPresentation_.showRoiAndScan(tools_.tool(toolId), *imageView_);
    imageView_->render();
}

// 根据当前选中工具刷新扫描方向提示箭头（无选中则清除）
void VisionController::updateScanArrow() {
    if (!imageView_) return;
    toolPresentation_.showScan(tools_.tool(currentToolId_), *imageView_);
}

// ---------------------------------------------------------------- 项目
void VisionController::newProject(const QString& dir, const QString& name) {
    domain::ProjectConfig meta;
    meta.projectName = name.toStdString();
    QString err;
    if (!project_.newProject(dir, meta, err)) {
        emit status("新建项目失败：" + err);
        return;
    }
    tools_.clear();
    measures_.clear();
    resetRuntime();
    refreshTree();
    emit projectChanged();
    emit status("已新建项目：" + name);
}

void VisionController::openProject(const QString& dir) {
    QString err;
    if (!project_.openProject(dir, err)) {
        emit status("打开项目失败：" + err);
        return;
    }
    tools_.buildFromConfig(project_.config());
    measures_.setItems(project_.config().measurementItems);
    resetRuntime();
    refreshTree();
    emit projectChanged();
    const QStringList issues = currentProjectValidationIssues();
    if (!issues.isEmpty()) {
        LOG_WARN("打开项目发现配置问题：" + issues.join("；").toStdString());
        emit status(QString("项目已打开，但发现 %1 个配置问题；请查看日志并修正").arg(issues.size()));
    } else {
        emit status("已打开项目：" + QString::fromStdString(project_.config().projectName));
    }
}

void VisionController::saveProject() {
    saveProjectNow();
}

bool VisionController::saveProjectNow() {
    if (!project_.hasProject()) { emit status("当前没有打开的项目"); return false; }
    // 保存前把最新工具配置与测量项写回项目配置
    project_.mutableConfig().toolConfigs      = tools_.exportConfigs();
    project_.mutableConfig().measurementItems = measures_.items();
    QString err;
    if (!project_.saveProject(err)) { emit status("保存失败：" + err); return false; }
    emit projectChanged();
    emit status("已保存项目");
    return true;
}

void VisionController::saveProjectAs(const QString& dir) {
    if (!project_.hasProject()) { emit status("当前没有打开的项目"); return; }
    project_.mutableConfig().toolConfigs      = tools_.exportConfigs();
    project_.mutableConfig().measurementItems = measures_.items();
    QString err;
    if (!project_.saveProjectAs(dir, err)) { emit status("另存为失败：" + err); return; }
    emit status("已另存为项目");
}

void VisionController::closeProject() {
    project_.closeProject();
    tools_.clear();
    measures_.clear();
    resetRuntime();
    refreshTree();
    emit projectChanged();
    emit status("已关闭项目");
}

// ---------------------------------------------------------------- 图像
void VisionController::loadImage(const QString& path) {
    std::string err;
    if (!image_.loadFromFile(path.toStdString(), err)) {
        emit status("加载图像失败：" + QString::fromStdString(err));
        return;
    }
    features_.clear();
    ranToolIds_.clear();
    tools_.clearRuntimeStates();
    if (resultTable_) resultTable_->clearAll();
    if (imageView_) {
        imageView_->clearOverlays();
        imageView_->showImage(image_.image(), image_.info().width, image_.info().height);
    }
    // 参数面板中的“最近结果”同样不能保留上一张图的数据。
    if (auto* templateTool = dynamic_cast<tools::TemplateMatchTool*>(tools_.tool(currentToolId_));
        templateTool && templatePanel_) {
        templatePanel_->setToolInfo(QString::fromStdString(templateTool->id()),
                                    QString::fromStdString(templateTool->name()),
                                    templateTool->params(), templateTool->lastResult());
    }
    emit status(QString("已加载图像：%1 (%2x%3)")
                    .arg(path).arg(image_.info().width).arg(image_.info().height));
}

// ---------------------------------------------------------------- 工具
void VisionController::addLineTool() {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    domain::LineToolParams params;
    // 若已加载图像，ROI 默认置于图像中心
    if (image_.hasImage()) {
        params.roi.centerRow = image_.info().height / 2.0;
        params.roi.centerCol = image_.info().width  / 2.0;
    } else {
        params.roi.centerRow = 200.0;
        params.roi.centerCol = 200.0;
    }
    params.roi.phi     = 0.0;
    params.roi.length1 = 80.0;
    params.roi.length2 = 20.0;
    params.roi.isValid = false;   // 新建后不显示 ROI，待用户手动绘制

    const std::string id = tools_.addLineTool("找直线", params, project_.idGenerator());
    markProjectModified();
    refreshTree();
    if (toolTree_) toolTree_->selectTool(QString::fromStdString(id));
    emit status("已添加找直线工具：" + QString::fromStdString(id));
}

void VisionController::addCircleTool() {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    domain::CircleToolParams params;
    // 若已加载图像，圆心默认置于图像中心，半径取较小边的四分之一
    if (image_.hasImage()) {
        params.roi.centerRow = image_.info().height / 2.0;
        params.roi.centerCol = image_.info().width  / 2.0;
        params.roi.radius    = std::min(image_.info().width, image_.info().height) / 4.0;
    } else {
        params.roi.centerRow = 200.0;
        params.roi.centerCol = 200.0;
        params.roi.radius    = 80.0;
    }
    params.roi.isValid = false;   // 新建后不显示 ROI，待用户手动绘制

    const std::string id = tools_.addCircleTool("找圆", params, project_.idGenerator());
    markProjectModified();
    refreshTree();
    if (toolTree_) toolTree_->selectTool(QString::fromStdString(id));
    emit status("已添加找圆工具：" + QString::fromStdString(id));
}

void VisionController::addEdgePairTool() {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    domain::EdgePairToolParams params;
    // 若已加载图像，ROI 默认置于图像中心（旋转矩形，与找直线一致）
    if (image_.hasImage()) {
        params.roi.centerRow = image_.info().height / 2.0;
        params.roi.centerCol = image_.info().width  / 2.0;
    } else {
        params.roi.centerRow = 200.0;
        params.roi.centerCol = 200.0;
    }
    params.roi.phi     = 0.0;
    params.roi.length1 = 100.0;
    params.roi.length2 = 40.0;
    params.roi.isValid = false;   // 新建后不显示 ROI，待用户手动绘制

    const std::string id = tools_.addEdgePairTool("找一对边", params, project_.idGenerator());
    markProjectModified();
    refreshTree();
    if (toolTree_) toolTree_->selectTool(QString::fromStdString(id));
    emit status("已添加找一对边工具：" + QString::fromStdString(id));
}

void VisionController::addTemplateMatchTool() {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    domain::TemplateMatchToolParams params;
    if (image_.hasImage()) {
        params.roi.centerRow = image_.info().height / 2.0;
        params.roi.centerCol = image_.info().width / 2.0;
    } else {
        params.roi.centerRow = 200.0; params.roi.centerCol = 200.0;
    }
    params.roi.length1 = 60.0; params.roi.length2 = 60.0; params.roi.isValid = false;
    const std::string id = tools_.addTemplateMatchTool("模板定位", params, project_.idGenerator());
    markProjectModified(); refreshTree();
    if (toolTree_) toolTree_->selectTool(QString::fromStdString(id));
    emit status("已添加模板定位工具；请加载图像后点击“绘制ROI”完成模板示教");
}

void VisionController::bindCurrentToolToTemplate() {
    auto* current = tools_.tool(currentToolId_);
    if (!current) { emit status("请先选择要绑定的工具"); return; }
    if (current->type() == constants::tool_type::TemplateMatch) {
        emit status("模板定位工具不能绑定到其他模板"); return;
    }
    QStringList choices{ "不绑定（固定 ROI）" };
    std::vector<std::string> ids{ "" };
    for (const auto& tool : tools_.all()) {
        if (tool->type() != constants::tool_type::TemplateMatch) continue;
        choices << QString("%1 [%2]").arg(QString::fromStdString(tool->name()), QString::fromStdString(tool->id()));
        ids.push_back(tool->id());
    }
    if (ids.size() == 1) { emit status("请先添加并示教一个模板定位工具"); return; }
    bool ok = false;
    const int currentIndex = std::max(0, static_cast<int>(std::find(ids.begin(), ids.end(), current->referenceToolId()) - ids.begin()));
    const QString choice = QInputDialog::getItem(nullptr, "绑定模板基准", "模板工具：", choices,
                                                  currentIndex, false, &ok);
    if (!ok) return;
    const int selected = choices.indexOf(choice);
    current->setReferenceToolId(ids.at(static_cast<size_t>(selected)));
    markProjectModified();
    emit status(selected == 0 ? "已取消模板绑定，工具将使用固定 ROI" : "已绑定模板基准；运行时 ROI 将自动跟随");
}

void VisionController::onToolSelected(const QString& toolId) {
    const std::string id = toolId.toStdString();
    auto* t = tools_.tool(id);
    if (!t) return;
    currentToolId_ = id;

    if (!toolParameters_.load(toolId, *t, paramPanel_, circlePanel_, edgePairPanel_, templatePanel_, paramStack_)) {
        if (paramStack_) paramStack_->setCurrentIndex(-1);
        emit status("模板定位：点击“绘制ROI”完成模板示教，再点击“运行当前工具”执行定位");
    }
    showToolRoi(id);
}

void VisionController::applyCurrentToolParams() {
    if (currentToolId_.empty()) { emit status("请先选择一个工具"); return; }
    if (ranToolIds_.count(currentToolId_) > 0) {
        emit status("当前工具已有运行结果；如需修改参数或 ROI，请先清除结果");
        return;
    }
    const QString id = QString::fromStdString(currentToolId_);

    auto* tool = tools_.tool(currentToolId_);
    if (!tool || !toolParameters_.apply(*tool, paramPanel_, circlePanel_, edgePairPanel_, templatePanel_)) {
        return;
    }
    markProjectModified();
    refreshTree();
    if (toolTree_) toolTree_->selectTool(id);
    showToolRoi(currentToolId_);
    emit status("已应用工具参数：" + id);
}

void VisionController::saveCurrentToolParams() {
    if (currentToolId_.empty()) { emit status("请先选择一个工具"); return; }
    if (ranToolIds_.count(currentToolId_) > 0) {
        emit status("当前工具已有运行结果；请先清除结果后再保存参数");
        return;
    }
    applyCurrentToolParams();
    if (saveProjectNow())
        emit status("参数已保存到项目文件");
}

void VisionController::drawRoiForCurrentTool() {
    if (currentToolId_.empty()) { emit status("请先选择一个工具"); return; }
    if (!image_.hasImage())     { emit status("请先加载图像");   return; }
    if (!imageView_)            return;
    if (ranToolIds_.count(currentToolId_) > 0) {
        emit status("当前工具已有运行结果；如需重新绘制 ROI，请先清除结果");
        return;
    }
    const QString id = QString::fromStdString(currentToolId_);
    if (auto* lt = dynamic_cast<tools::LineMeasureTool*>(tools_.tool(currentToolId_))) {
        auto roi = lt->params().roi;
        imageView_->clearOverlays(); imageView_->addRoi(roi);
        if (!imageView_->drawRoi(roi)) { imageView_->render(); emit status("已取消绘制 ROI"); return; }
        auto p = lt->params(); p.roi = roi; lt->setParams(p); markProjectModified();
        if (paramPanel_) paramPanel_->setToolInfo(id, QString::fromStdString(lt->name()), p);
        showToolRoi(currentToolId_);
    } else if (auto* ct = dynamic_cast<tools::CircleMeasureTool*>(tools_.tool(currentToolId_))) {
        auto roi = ct->params().roi;
        imageView_->clearOverlays(); imageView_->addCircleRoi(roi);
        if (!imageView_->drawCircleRoi(roi)) { imageView_->render(); emit status("已取消绘制圆 ROI"); return; }
        auto p = ct->params(); p.roi = roi; ct->setParams(p); markProjectModified();
        if (circlePanel_) circlePanel_->setToolInfo(id, QString::fromStdString(ct->name()), p);
        showToolRoi(currentToolId_);
    } else if (auto* et = dynamic_cast<tools::EdgePairMeasureTool*>(tools_.tool(currentToolId_))) {
        auto roi = et->params().roi;
        imageView_->clearOverlays(); imageView_->addRoi(roi);
        if (!imageView_->drawRoi(roi)) { imageView_->render(); emit status("已取消绘制 ROI"); return; }
        auto p = et->params(); p.roi = roi; et->setParams(p); markProjectModified();
        if (edgePairPanel_) edgePairPanel_->setToolInfo(id, QString::fromStdString(et->name()), p);
        showToolRoi(currentToolId_);
    } else if (auto* tt = dynamic_cast<tools::TemplateMatchTool*>(tools_.tool(currentToolId_))) {
        auto roi = tt->params().roi;
        imageView_->clearOverlays(); imageView_->addRoi(roi);
        if (!imageView_->drawRoi(roi)) { imageView_->render(); emit status("已取消绘制模板 ROI"); return; }
        auto p = tt->params(); p.roi = roi; tt->setParams(p);
        const QString modelPath = QDir(project_.projectDir()).filePath(
            QString("models/%1.shm").arg(QString::fromStdString(tt->id())));
        auto context = makeContext();
        if (!tt->teach(context, modelPath.toStdString())) {
            emit status("模板示教失败：" + QString::fromStdString(tt->lastError())); return;
        }
        markProjectModified(); showToolRoi(currentToolId_);
        if (templatePanel_) templatePanel_->setToolInfo(id, QString::fromStdString(tt->name()), tt->params(), tt->lastResult());
        emit status("模板示教完成，模型已保存到项目 models 目录");
    }
}

void VisionController::clearResults() {
    features_.clear();
    ranToolIds_.clear();
    if (resultTable_) resultTable_->clearAll();
    if (imageView_) {
        // 保留当前工具的 ROI 显示
        if (!currentToolId_.empty()) {
            showToolRoi(currentToolId_);
        } else {
            imageView_->clearOverlays();
            imageView_->render();
        }
    }
    emit status("已清除结果");
}

void VisionController::fitWindow() {
    if (imageView_) imageView_->fitWindow();
}

void VisionController::originalSize() {
    if (imageView_) imageView_->originalSize();
}

void VisionController::runCurrentTool() {
    if (currentToolId_.empty()) { emit status("请先选择一个工具"); return; }
    if (!image_.hasImage())     { emit status("请先加载图像"); return; }
    auto ctx = makeContext();
    auto* selectedTool = tools_.tool(currentToolId_);
    if (selectedTool && !selectedTool->referenceToolId().empty()) {
        auto* reference = dynamic_cast<tools::TemplateMatchTool*>(tools_.tool(selectedTool->referenceToolId()));
        if (!reference) { emit status("绑定的模板工具不存在，请重新绑定"); return; }
        if (!reference->run(ctx)) {
            if (resultTable_) resultTable_->clearAll();
            toolPresentation_.present(*reference, imageView_, resultTable_, true);
            if (imageView_) imageView_->render();
            emit status("基准模板定位失败：" + QString::fromStdString(reference->lastError()));
            return;
        }
        const auto& taught = reference->params().roi;
        const auto& pose = reference->lastResult();
        ctx.roiTransform = {true, taught.centerRow, taught.centerCol, pose.row, pose.col, pose.angle};
    }
    if (auto* t = tools_.tool(currentToolId_)) {
        features_.removeFeature(t->outputFeatureId());
    }
    ranToolIds_.erase(currentToolId_);
    tools_.runTool(currentToolId_, ctx);
    if (auto* tool = tools_.tool(currentToolId_)) {
        const auto presentation = toolPresentation_.present(*tool, imageView_, resultTable_, true);
        if (imageView_) imageView_->render();
        if (presentation.success) ranToolIds_.insert(currentToolId_);
        if (presentation.handled) emit status(presentation.statusMessage);
    }
}

void VisionController::runAll() {
    if (running_) { emit status("流程正在运行，请稍候"); return; }
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    if (!image_.hasImage())     { emit status("请先加载图像"); return; }
    const QStringList issues = currentProjectValidationIssues();
    if (!issues.isEmpty()) {
        emit status(QString("流程未启动：项目配置存在 %1 个问题，请查看日志").arg(issues.size()));
        LOG_WARN("流程启动前校验失败：" + issues.join("；").toStdString());
        return;
    }

    features_.clear();
    ranToolIds_.clear();
    running_ = true;
    emit busyChanged(true);
    emit status("流程运行中...");
    cancelRunToken_ = std::make_shared<std::atomic_bool>(false);
    const auto cancelToken = cancelRunToken_;
    runAllWatcher_.setFuture(QtConcurrent::run([this, cancelToken] {
        auto ctx = makeContext();
        return executionService_.execute(tools_, measures_, features_, ctx, *cancelToken);
    }));
}

void VisionController::cancelRunAll() {
    if (!running_ || !cancelRunToken_) return;
    cancelRunToken_->store(true);
    emit status("已请求取消，当前工具完成后将停止流程");
}

void VisionController::presentRunAllResult(const manager::ToolExecutionResult& pr) {
    if (!pr.fatalError.empty()) {
        emit status("流程异常终止：" + QString::fromStdString(pr.fatalError));
        return;
    }
    if (pr.cancelled) {
        emit status(QString("流程已取消：已完成工具 %1/%2")
                        .arg(pr.toolOkCount).arg(pr.toolRunCount));
        return;
    }
    if (imageView_) imageView_->clearOverlays();
    for (const auto& t : tools_.all()) {
        const auto presentation = toolPresentation_.present(*t, imageView_, resultTable_, false);
        if (presentation.success) ranToolIds_.insert(t->id());
    }
    if (imageView_) imageView_->render();
    if (resultTable_) resultTable_->setMeasurementResults(pr.measurements);

    emit status(QString("流程完成：工具 %1/%2 成功，测量项 %3 个")
                    .arg(pr.toolOkCount).arg(pr.toolRunCount).arg(pr.measurements.size()));
}

// ---------------------------------------------------------------- 测量项（V0.2）
void VisionController::addLineLineDistance(const QString& name,
                                           const QString& feature1, const QString& feature2,
                                           double nominal, double upperTol, double lowerTol,
                                           const QString& unit) {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    if (feature1.isEmpty() || feature2.isEmpty() || feature1 == feature2) {
        emit status("请选择两条不同的直线特征");
        return;
    }

    domain::MeasurementItem item;
    item.measurementId   = project_.idGenerator().next("Measure");
    item.measurementName = name.toStdString();
    item.measurementType = constants::measure_type::LineLineDistance;
    item.inputFeatureIds = { feature1.toStdString(), feature2.toStdString() };
    item.nominalValue    = nominal;
    item.upperTolerance  = upperTol;
    item.lowerTolerance  = lowerTol;
    item.unit            = unit.toStdString();
    item.enabled         = true;

    measures_.addItem(item);
    markProjectModified();
    refreshTree();
    emit status(QString("已添加线线距离测量项：%1 (%2, %3)")
                    .arg(QString::fromStdString(item.measurementId))
                    .arg(feature1).arg(feature2));
}

// 两线夹角：两条直线特征，结果单位为角度（°）
void VisionController::addLineAngle(const QString& name,
                                    const QString& feature1, const QString& feature2,
                                    double nominal, double upperTol, double lowerTol,
                                    const QString& unit) {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    if (feature1.isEmpty() || feature2.isEmpty() || feature1 == feature2) {
        emit status("请选择两条不同的直线特征");
        return;
    }

    domain::MeasurementItem item;
    item.measurementId   = project_.idGenerator().next("Measure");
    item.measurementName = name.toStdString();
    item.measurementType = constants::measure_type::LineAngle;
    item.inputFeatureIds = { feature1.toStdString(), feature2.toStdString() };
    item.nominalValue    = nominal;
    item.upperTolerance  = upperTol;
    item.lowerTolerance  = lowerTol;
    item.unit            = unit.toStdString();
    item.enabled         = true;

    measures_.addItem(item);
    markProjectModified();
    refreshTree();
    emit status(QString("已添加两线夹角测量项：%1 (%2, %3)")
                    .arg(QString::fromStdString(item.measurementId))
                    .arg(feature1).arg(feature2));
}

// ---------------------------------------------------------------- 测量项（V0.3）
void VisionController::addCircleMeasurement(const QString& name, const QString& measureType,
                                            const QString& feature,
                                            double nominal, double upperTol, double lowerTol,
                                            const QString& unit) {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    if (feature.isEmpty()) { emit status("请选择一个圆特征"); return; }
    const std::string type = measureType.toStdString();
    if (type != constants::measure_type::CircleRadius &&
        type != constants::measure_type::CircleDiameter) {
        emit status("无效的圆测量类型");
        return;
    }

    domain::MeasurementItem item;
    item.measurementId   = project_.idGenerator().next("Measure");
    item.measurementName = name.toStdString();
    item.measurementType = type;
    item.inputFeatureIds = { feature.toStdString() };
    item.nominalValue    = nominal;
    item.upperTolerance  = upperTol;
    item.lowerTolerance  = lowerTol;
    item.unit            = unit.toStdString();
    item.enabled         = true;

    measures_.addItem(item);
    markProjectModified();
    refreshTree();
    const QString kind = (type == constants::measure_type::CircleRadius) ? "半径" : "直径";
    emit status(QString("已添加圆%1测量项：%2 (%3)")
                    .arg(kind)
                    .arg(QString::fromStdString(item.measurementId))
                    .arg(feature));
}

// ---------------------------------------------------------------- 测量项（V0.4）
void VisionController::addDistanceMeasurement(const QString& name, const QString& measureType,
                                              const QString& feature1, const QString& feature2,
                                              double nominal, double upperTol, double lowerTol,
                                              const QString& unit) {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    const std::string type = measureType.toStdString();
    if (type != constants::measure_type::CircleCenterDist &&
        type != constants::measure_type::LineToCircleCenter) {
        emit status("无效的距离测量类型");
        return;
    }
    if (feature1.isEmpty() || feature2.isEmpty()) {
        emit status("请选择两个输入特征");
        return;
    }
    // 圆心距要求两个不同的圆特征；线到圆心顺序固定为 [直线, 圆]
    if (type == constants::measure_type::CircleCenterDist && feature1 == feature2) {
        emit status("圆心距请选择两个不同的圆特征");
        return;
    }

    domain::MeasurementItem item;
    item.measurementId   = project_.idGenerator().next("Measure");
    item.measurementName = name.toStdString();
    item.measurementType = type;
    item.inputFeatureIds = { feature1.toStdString(), feature2.toStdString() };
    item.nominalValue    = nominal;
    item.upperTolerance  = upperTol;
    item.lowerTolerance  = lowerTol;
    item.unit            = unit.toStdString();
    item.enabled         = true;

    measures_.addItem(item);
    markProjectModified();
    refreshTree();
    const QString kind = (type == constants::measure_type::CircleCenterDist)
                             ? "圆心距" : "线到圆心距离";
    emit status(QString("已添加%1测量项：%2 (%3, %4)")
                    .arg(kind)
                    .arg(QString::fromStdString(item.measurementId))
                    .arg(feature1).arg(feature2));
}

// ---------------------------------------------------------------- 测量项（V0.5）
void VisionController::addEdgePairMeasurement(const QString& name, const QString& feature,
                                              double nominal, double upperTol, double lowerTol,
                                              const QString& unit) {
    if (!project_.hasProject()) { emit status("请先新建或打开项目"); return; }
    if (feature.isEmpty()) { emit status("请选择一个一对边特征"); return; }

    domain::MeasurementItem item;
    item.measurementId   = project_.idGenerator().next("Measure");
    item.measurementName = name.toStdString();
    item.measurementType = constants::measure_type::EdgePairDistance;
    item.inputFeatureIds = { feature.toStdString() };
    item.nominalValue    = nominal;
    item.upperTolerance  = upperTol;
    item.lowerTolerance  = lowerTol;
    item.unit            = unit.toStdString();
    item.enabled         = true;

    measures_.addItem(item);
    markProjectModified();
    refreshTree();
    emit status(QString("已添加一对边距离测量项：%1 (%2)")
                    .arg(QString::fromStdString(item.measurementId))
                    .arg(feature));
}

bool VisionController::measurementItem(const QString& measurementId,
                                       domain::MeasurementItem* item) const {
    if (!item) return false;
    const std::string id = measurementId.toStdString();
    for (const auto& current : measures_.items()) {
        if (current.measurementId == id) {
            *item = current;
            return true;
        }
    }
    return false;
}

bool VisionController::updateMeasurementItem(const domain::MeasurementItem& item) {
    if (!project_.hasProject() || !measures_.updateItem(item)) return false;
    markProjectModified();
    refreshTree();
    if (resultTable_) resultTable_->clearAll();
    emit status(QString("已更新测量项：%1").arg(QString::fromStdString(item.measurementId)));
    return true;
}

// ---------------------------------------------------------------- 删除
void VisionController::removeTool(const QString& toolId) {
    const std::string id = toolId.toStdString();
    auto* t = tools_.tool(id);
    if (!t) { emit status("删除失败：找不到工具 " + toolId); return; }

    // 连同工具输出的特征一并移除（后续测量项若引用该特征将在运行时报缺失）
    const std::string featId = t->outputFeatureId();
    if (!featId.empty()) features_.removeFeature(featId);

    if (!tools_.removeTool(id)) { emit status("删除失败：" + toolId); return; }

    // 若删除的是当前工具，清空选中态与参数面板
    if (currentToolId_ == id) {
        currentToolId_.clear();
        if (paramPanel_)    paramPanel_->clearPanel();
        if (circlePanel_)   circlePanel_->clearPanel();
        if (edgePairPanel_) edgePairPanel_->clearPanel();
        if (templatePanel_) templatePanel_->clearPanel();
    }

    markProjectModified();
    refreshTree();
    if (imageView_) {
        imageView_->clearOverlays();
        if (!currentToolId_.empty()) {
            showToolRoi(currentToolId_);   // 仍有选中工具则重绘其 ROI 与极性箭头
        } else {
            imageView_->clearScanArrow();
            imageView_->render();
        }
    }
    emit status("已删除工具：" + toolId);
}

void VisionController::removeMeasurement(const QString& measurementId) {
    if (!measures_.removeItem(measurementId.toStdString())) {
        emit status("删除失败：找不到测量项 " + measurementId);
        return;
    }
    markProjectModified();
    refreshTree();
    if (resultTable_) resultTable_->clearAll();
    emit status("已删除测量项：" + measurementId);
}

} // namespace app
