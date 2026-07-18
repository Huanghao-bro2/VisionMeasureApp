#include "main_window.h"
#include <QDockWidget>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QStackedWidget>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <QAction>
#include <QMessageBox>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolButton>
#include <QIcon>
#include <QSize>
#include <QLabel>
#include <QFrame>
#include <QShowEvent>
#include <QCloseEvent>

#include "vision_controller.h"
#include "ui/image_view_widget.h"
#include "ui/tool_tree_widget.h"
#include "ui/line_tool_param_panel.h"
#include "ui/circle_tool_param_panel.h"
#include "ui/edge_pair_tool_param_panel.h"
#include "ui/template_match_tool_param_panel.h"
#include "ui/result_table_widget.h"
#include "ui/log_panel.h"
#include "ui/measurement_dialog.h"
#include "ui/circle_measurement_dialog.h"
#include "ui/distance_measurement_dialog.h"
#include "ui/edge_pair_measurement_dialog.h"
#include "common/app_config.h"
#include "common/constants.h"

namespace app {

namespace {
// 所有测量项目统一存放的固定根目录
// 新建与打开项目统一使用工作区下的 projects 目录。
QString projectsRoot() {
    return "D:/Upper_Computer/projects";
}

QString defaultProjectsDir() {
    const QString dir = projectsRoot();
    return QDir(dir).exists() ? dir : QString();
}
} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QString::fromStdString(std::string(config::AppName) + " " + config::AppVersion));
    resize(1280, 820);
    setWindowState(windowState() | Qt::WindowMaximized);
    setDockNestingEnabled(false);
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    controller_ = new VisionController(this);

    createCentral();
    createDocks();
    controller_->setViews(imageView_, toolTree_, paramPanel_, circlePanel_, edgePairPanel_, templatePanel_,
                          paramStack_, resultTable_);
    createActions();
    wireSignals();

    logPanel_->attachToLogger();
    statusBar()->showMessage("就绪");
}

void MainWindow::createCentral() {
    imageView_ = new ui::ImageViewWidget(this);

    // 图像操作栏（位于预览区上方）：缩放 / 适应窗口 / 原始大小
    auto* bar = new QWidget(this);
    auto* barLayout = new QHBoxLayout(bar);
    barLayout->setContentsMargins(4, 2, 4, 2);
    barLayout->setSpacing(4);

    auto addBtn = [&](const QString& text, const QString& tip, const QString& iconPath, auto slot) {
        auto* btn = new QToolButton(bar);
        btn->setText(text);
        btn->setIcon(QIcon(iconPath));
        btn->setIconSize(QSize(20, 20));
        btn->setToolTip(tip);
        btn->setAutoRaise(true);
        connect(btn, &QToolButton::clicked, imageView_, slot);
        barLayout->addWidget(btn);
        return btn;
    };
    auto addSeparator = [&]() {
        auto* line = new QFrame(bar);
        line->setFrameShape(QFrame::VLine);
        line->setFrameShadow(QFrame::Sunken);
        barLayout->addWidget(line);
    };

    addBtn("放大", "放大图像", ":/icons/zoom_in.svg", &ui::ImageViewWidget::zoomIn);
    addBtn("缩小", "缩小图像", ":/icons/zoom_out.svg", &ui::ImageViewWidget::zoomOut);
    addSeparator();
    addBtn("适应窗口", "整幅图像等比适应窗口", ":/icons/fit_window.svg", &ui::ImageViewWidget::fitWindow);
    addBtn("原始大小", "1:1 像素显示", ":/icons/original_size.svg", &ui::ImageViewWidget::originalSize);

    barLayout->addStretch(1);
    zoomLabel_ = new QLabel("缩放：--", bar);
    barLayout->addWidget(zoomLabel_);
    connect(imageView_, &ui::ImageViewWidget::viewChanged, this,
            [this](double percent) {
                zoomLabel_->setText(QString("缩放：%1%").arg(percent, 0, 'f', 0));
            });

    // 组合：操作栏在上、图像视图在下，作为中央部件
    auto* central = new QWidget(this);
    auto* v = new QVBoxLayout(central);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(0);
    v->addWidget(bar);
    v->addWidget(imageView_, 1);
    setCentralWidget(central);
}

void MainWindow::createDocks() {
    // 左：工具树
    toolTree_ = new ui::ToolTreeWidget(this);
    leftDock_ = new QDockWidget("工具流程", this);
    leftDock_->setObjectName("dockToolFlow");
    leftDock_->setWidget(toolTree_);
    addDockWidget(Qt::LeftDockWidgetArea, leftDock_);

    // 右：参数面板（线/圆/一对边多个面板叠放，按选中工具类型切换）
    paramPanel_    = new ui::LineToolParamPanel(this);
    circlePanel_   = new ui::CircleToolParamPanel(this);
    edgePairPanel_ = new ui::EdgePairToolParamPanel(this);
    templatePanel_ = new ui::TemplateMatchToolParamPanel(this);
    paramStack_    = new QStackedWidget(this);
    paramStack_->addWidget(paramPanel_);
    paramStack_->addWidget(circlePanel_);
    paramStack_->addWidget(edgePairPanel_);
    paramStack_->addWidget(templatePanel_);
    rightDock_ = new QDockWidget("工具参数", this);
    rightDock_->setObjectName("dockToolParams");
    rightDock_->setWidget(paramStack_);
    addDockWidget(Qt::RightDockWidgetArea, rightDock_);

    // 结果 / 日志（单层标签，直接承载三页，避免双层 Tab 嵌套吃掉高度）
    resultTable_ = new ui::ResultTableWidget(this);
    logPanel_    = new ui::LogPanel(this);
    auto* bottomTabs = new QTabWidget(this);
    bottomTabs->addTab(resultTable_->toolTable(),    "工具结果");
    bottomTabs->addTab(resultTable_->measureTable(), "测量结果");
    bottomTabs->addTab(logPanel_, "日志");
    bottomDock_ = new QDockWidget("结果 / 日志", this);
    bottomDock_->setObjectName("dockResultLog");
    bottomDock_->setWidget(bottomTabs);
    addDockWidget(Qt::BottomDockWidgetArea, bottomDock_);

    // 左右面板给出稳定初值，结果/日志保持横向空间，避免表格列被挤成窄条。
    resizeDocks({leftDock_, rightDock_}, {240, 360}, Qt::Horizontal);
    resizeDocks({bottomDock_}, {220}, Qt::Vertical);
}

void MainWindow::createActions() {
    auto* fileMenu = menuBar()->addMenu("项目(&P)");
    auto* toolBar  = addToolBar("主工具栏");
    toolBar->setObjectName("mainToolBar");

    auto addAct = [&](const QString& text, QMenu* menu, auto slot, bool onToolBar = true) {
        auto* act = new QAction(text, this);
        menu->addAction(act);
        if (onToolBar) toolBar->addAction(act);
        connect(act, &QAction::triggered, this, slot);
        return act;
    };
    auto addCtrlAct = [&](const QString& text, QMenu* menu, auto slot, bool onToolBar = true) {
        auto* act = new QAction(text, this);
        menu->addAction(act);
        if (onToolBar) toolBar->addAction(act);
        connect(act, &QAction::triggered, controller_, slot);
        return act;
    };
    // 只放在主工具栏的动作，不出现在菜单中。
    auto addToolBarCtrlAct = [&](const QString& text, auto slot) {
        auto* act = new QAction(text, this);
        toolBar->addAction(act);
        connect(act, &QAction::triggered, controller_, slot);
        return act;
    };

    addAct("新建项目", fileMenu, &MainWindow::onNewProject, false);
    addAct("打开项目", fileMenu, &MainWindow::onOpenProject, false);
    recentProjectsMenu_ = fileMenu->addMenu("最近项目");
    refreshRecentProjectsMenu();
    fileMenu->addSeparator();
    // 保存 / 关闭直接转发给控制器
    {
        auto* saveAct = new QAction("保存项目", this);
        fileMenu->addAction(saveAct);
        connect(saveAct, &QAction::triggered, controller_, &VisionController::saveProject);
    }
    addAct("另存为", fileMenu, &MainWindow::onSaveProjectAs, false);
    addAct("关闭项目", fileMenu, &MainWindow::onCloseProject, false);

    auto* imageMenu = menuBar()->addMenu("图像(&I)");
    addAct("加载图像", imageMenu, &MainWindow::onLoadImage, false);
    imageMenu->addSeparator();
    // 图像显示与结果（设计文档 17.2 图像菜单）
    addCtrlAct("适应窗口", imageMenu, &VisionController::fitWindow, false);
    addCtrlAct("原始大小", imageMenu, &VisionController::originalSize, false);
    imageMenu->addSeparator();

    auto* toolMenu = menuBar()->addMenu("工具(&T)");
    // 新增工具统一从“工具”菜单进入，避免主工具栏堆满重复入口。
    addCtrlAct("添加找直线工具", toolMenu, &VisionController::addLineTool, false);
    addCtrlAct("添加找圆工具", toolMenu, &VisionController::addCircleTool, false);
    addCtrlAct("添加找一对边工具", toolMenu, &VisionController::addEdgePairTool, false);
    addCtrlAct("添加模板定位工具", toolMenu, &VisionController::addTemplateMatchTool, false);
    addCtrlAct("绑定到模板基准", toolMenu, &VisionController::bindCurrentToolToTemplate, false);

    // 保留在工具栏，避免与“工具”菜单中的创建/配置入口重复。
    addToolBarCtrlAct("绘制ROI", &VisionController::drawRoiForCurrentTool);
    addToolBarCtrlAct("运行当前工具", &VisionController::runCurrentTool);
    addToolBarCtrlAct("运行全部", &VisionController::runAll);

    // 测量菜单（V0.2 / V0.3 / V0.4）：线线距离 + 圆半径/直径 + 圆心距/线圆心距 + OK/NG 判定
    auto* measureMenu = menuBar()->addMenu("测量(&M)");
    // 新增测量项同样只保留菜单入口。
    addAct("添加线线距离测量", measureMenu, &MainWindow::onAddLineLineDistance, false);
    addAct("添加两线夹角测量", measureMenu, &MainWindow::onAddLineAngle, false);
    addAct("添加圆半径/直径测量", measureMenu, &MainWindow::onAddCircleMeasurement, false);
    addAct("添加距离测量（圆心距/线圆心距）", measureMenu, &MainWindow::onAddDistanceMeasurement, false);
    addAct("添加一对边距离测量", measureMenu, &MainWindow::onAddEdgePairMeasurement, false);

    // 视图菜单：切换各停靠面板显隐（设计文档 17.1/17.2）
    auto* viewMenu = menuBar()->addMenu("视图(&V)");
    // 工具栏显隐开关（功能菜单栏已有，允许收起工具栏节省空间）
    {
        auto* toggleToolBar = toolBar->toggleViewAction();
        toggleToolBar->setText("工具栏");
        viewMenu->addAction(toggleToolBar);
    }
    viewMenu->addSeparator();
    viewMenu->addAction(leftDock_->toggleViewAction());
    viewMenu->addAction(rightDock_->toggleViewAction());
    viewMenu->addAction(bottomDock_->toggleViewAction());
    viewMenu->addSeparator();
    {
        auto* restoreAct = new QAction("恢复默认布局", this);
        viewMenu->addAction(restoreAct);
        connect(restoreAct, &QAction::triggered, this, &MainWindow::onRestoreDefaultLayout);
    }

    // 帮助菜单
    auto* helpMenu = menuBar()->addMenu("帮助(&H)");
    {
        auto* aboutAct = new QAction("关于", this);
        helpMenu->addAction(aboutAct);
        connect(aboutAct, &QAction::triggered, this, &MainWindow::onAbout);
    }
}

void MainWindow::wireSignals() {
    connect(toolTree_,  &ui::ToolTreeWidget::toolSelected,
            controller_, &VisionController::onToolSelected);
    connect(toolTree_, &ui::ToolTreeWidget::measurementDoubleClicked,
            this, &MainWindow::onEditMeasurement);
    // 工具树右键删除：先确认再交由控制器执行（删除工具会连带移除其输出特征）
    connect(toolTree_, &ui::ToolTreeWidget::deleteToolRequested, this,
            [this](const QString& toolId) {
                if (QMessageBox::question(
                        this, "删除工具",
                        QString("确定删除工具 %1 吗？\n其输出特征将一并移除，"
                                "引用该特征的测量项将无法运行。").arg(toolId))
                    == QMessageBox::Yes) {
                    controller_->removeTool(toolId);
                }
            });
    connect(toolTree_, &ui::ToolTreeWidget::deleteMeasurementRequested, this,
            [this](const QString& measurementId) {
                if (QMessageBox::question(
                        this, "删除测量项",
                        QString("确定删除测量项 %1 吗？").arg(measurementId))
                    == QMessageBox::Yes) {
                    controller_->removeMeasurement(measurementId);
                }
            });
    connect(paramPanel_, &ui::LineToolParamPanel::parametersEdited,
            controller_, &VisionController::applyCurrentToolParams);
    connect(paramPanel_, &ui::LineToolParamPanel::saveRequested,
            controller_, &VisionController::saveCurrentToolParams);
    connect(paramPanel_, &ui::LineToolParamPanel::runRequested,
            controller_, &VisionController::runCurrentTool);
    connect(paramPanel_, &ui::LineToolParamPanel::clearResultsRequested,
            controller_, &VisionController::clearResults);
    connect(circlePanel_, &ui::CircleToolParamPanel::parametersEdited,
            controller_, &VisionController::applyCurrentToolParams);
    connect(circlePanel_, &ui::CircleToolParamPanel::saveRequested,
            controller_, &VisionController::saveCurrentToolParams);
    connect(circlePanel_, &ui::CircleToolParamPanel::runRequested,
            controller_, &VisionController::runCurrentTool);
    connect(circlePanel_, &ui::CircleToolParamPanel::clearResultsRequested,
            controller_, &VisionController::clearResults);
    connect(edgePairPanel_, &ui::EdgePairToolParamPanel::parametersEdited,
            controller_, &VisionController::applyCurrentToolParams);
    connect(edgePairPanel_, &ui::EdgePairToolParamPanel::saveRequested,
            controller_, &VisionController::saveCurrentToolParams);
    connect(edgePairPanel_, &ui::EdgePairToolParamPanel::runRequested,
            controller_, &VisionController::runCurrentTool);
    connect(edgePairPanel_, &ui::EdgePairToolParamPanel::clearResultsRequested,
            controller_, &VisionController::clearResults);
    connect(templatePanel_, &ui::TemplateMatchToolParamPanel::parametersEdited,
            controller_, &VisionController::applyCurrentToolParams);
    connect(templatePanel_, &ui::TemplateMatchToolParamPanel::saveRequested,
            controller_, &VisionController::saveCurrentToolParams);
    connect(templatePanel_, &ui::TemplateMatchToolParamPanel::runRequested,
            controller_, &VisionController::runCurrentTool);
    connect(templatePanel_, &ui::TemplateMatchToolParamPanel::clearResultsRequested,
            controller_, &VisionController::clearResults);
    connect(controller_, &VisionController::status, this,
            [this](const QString& msg) { statusBar()->showMessage(msg, 8000); });
    connect(controller_, &VisionController::projectChanged, this,
            [this] { updateProjectWindowTitle(); });
    connect(controller_, &VisionController::busyChanged, this,
            [this](bool busy) {
                setEnabled(!busy);
                if (busy) statusBar()->showMessage("流程运行中，界面暂时锁定...", 0);
            });
}

// ---------------------------------------------------------------- 槽
void MainWindow::onNewProject() {
    if (!confirmSaveIfModified()) return;
    // 只需输入项目名称，自动在固定根目录 projects 下创建以项目名命名的子文件夹
    QInputDialog dialog(this);
    dialog.setWindowTitle("新建项目");
    dialog.setLabelText("项目名称：");
    dialog.setInputMode(QInputDialog::TextInput);
    dialog.setTextValue("新项目");
    dialog.resize(300, 280);
    if (dialog.exec() != QDialog::Accepted) return;

    const QString name = dialog.textValue();
    const QString folder = name.trimmed();
    if (folder.isEmpty()) return;

    // 项目名将作为文件夹名，禁止包含非法路径字符
    if (folder.contains(QRegularExpression(R"([\\/:*?"<>|])"))) {
        QMessageBox::warning(this, "提示",
                             "项目名称不能包含下列字符： \\ / : * ? \" < > |");
        return;
    }

    // 确保根目录存在
    const QString root = projectsRoot();
    if (!QDir().mkpath(root)) {
        QMessageBox::warning(this, "提示",
                             QString("无法创建项目根目录：\n%1").arg(root));
        return;
    }

    const QString projectDir = QDir(root).filePath(folder);
    // 若该子目录下已存在项目配置，提示是否覆盖
    const QString cfgPath =
        QDir(projectDir).filePath(QString::fromUtf8(config::ProjectFileName));
    if (QFileInfo::exists(cfgPath) &&
        QMessageBox::question(
            this, "项目已存在",
            QString("目录\n%1\n下已存在同名项目，是否覆盖其配置？").arg(projectDir))
            != QMessageBox::Yes) {
        return;
    }
    controller_->newProject(projectDir, folder);
    if (controller_->projectDir() == projectDir) addRecentProject(projectDir);
}

void MainWindow::onOpenProject() {
    if (!confirmSaveIfModified()) return;
    const QString dir = QFileDialog::getExistingDirectory(
        this, "选择项目目录", defaultProjectsDir());
    if (dir.isEmpty()) return;
    controller_->openProject(dir);
    if (controller_->projectDir() == dir) addRecentProject(dir);
}

void MainWindow::onSaveProjectAs() {
    const QString dir = QFileDialog::getExistingDirectory(this, "另存为目录");
    if (dir.isEmpty()) return;
    controller_->saveProjectAs(dir);
}

void MainWindow::onCloseProject() {
    if (!confirmSaveIfModified()) return;
    controller_->closeProject();
}

void MainWindow::onLoadImage() {
    // 默认定位到 HALCON 示例图像目录，不存在时回退到当前目录
    const QString kHalconImages =
        "D:/Halconinstall/HALCON-25.11-Progress/examples/images";
    const QString startDir = QDir(kHalconImages).exists() ? kHalconImages : QString();
    const QString path = QFileDialog::getOpenFileName(
        this, "选择图像", startDir,
        "图像文件 (*.png *.bmp *.jpg *.jpeg *.tif *.tiff);;所有文件 (*.*)");
    if (path.isEmpty()) return;
    controller_->loadImage(path);
}

void MainWindow::onAddLineLineDistance() {
    const QStringList feats = controller_->availableLineFeatureIds();
    if (feats.size() < 2) {
        QMessageBox::information(
            this, "提示",
            "线线距离需要两条直线特征。\n请先添加至少两个“找直线”工具，再创建测量项。");
        return;
    }
    ui::MeasurementDialog dlg(feats, this);
    if (dlg.exec() != QDialog::Accepted) return;
    controller_->addLineLineDistance(dlg.name(), dlg.feature1(), dlg.feature2(),
                                     dlg.nominal(), dlg.upperTol(), dlg.lowerTol(),
                                     dlg.unit());
}

void MainWindow::onAddLineAngle() {
    const QStringList feats = controller_->availableLineFeatureIds();
    if (feats.size() < 2) {
        QMessageBox::information(
            this, "提示",
            "两线夹角需要两条直线特征。\n请先添加至少两个“找直线”工具，再创建测量项。");
        return;
    }
    // angleMode=true：对话框按“夹角”配置（默认名/标称 90/单位 °）
    ui::MeasurementDialog dlg(feats, this, true);
    if (dlg.exec() != QDialog::Accepted) return;
    controller_->addLineAngle(dlg.name(), dlg.feature1(), dlg.feature2(),
                              dlg.nominal(), dlg.upperTol(), dlg.lowerTol(),
                              dlg.unit());
}

void MainWindow::onAddCircleMeasurement() {
    const QStringList feats = controller_->availableCircleFeatureIds();
    if (feats.isEmpty()) {
        QMessageBox::information(
            this, "提示",
            "圆半径/直径测量需要一个圆特征。\n请先添加“找圆”工具，再创建测量项。");
        return;
    }
    ui::CircleMeasurementDialog dlg(feats, this);
    if (dlg.exec() != QDialog::Accepted) return;
    controller_->addCircleMeasurement(dlg.name(), dlg.measureType(), dlg.feature(),
                                      dlg.nominal(), dlg.upperTol(), dlg.lowerTol(),
                                      dlg.unit());
}

void MainWindow::onAddDistanceMeasurement() {
    const QStringList lineFeats   = controller_->availableLineFeatureIds();
    const QStringList circleFeats = controller_->availableCircleFeatureIds();
    // 圆心距需 2 个圆；线圆心距需 1 线 + 1 圆。二者至少满足其一才可创建。
    const bool canCircleCircle = circleFeats.size() >= 2;
    const bool canLineCircle   = !lineFeats.isEmpty() && !circleFeats.isEmpty();
    if (!canCircleCircle && !canLineCircle) {
        QMessageBox::information(
            this, "提示",
            "距离测量需要圆/直线特征。\n"
            "圆心距需两个“找圆”工具；线到圆心距离需一个“找直线”与一个“找圆”工具。");
        return;
    }
    ui::DistanceMeasurementDialog dlg(lineFeats, circleFeats, this);
    if (dlg.exec() != QDialog::Accepted) return;
    controller_->addDistanceMeasurement(dlg.name(), dlg.measureType(),
                                        dlg.feature1(), dlg.feature2(),
                                        dlg.nominal(), dlg.upperTol(), dlg.lowerTol(),
                                        dlg.unit());
}

void MainWindow::onAddEdgePairMeasurement() {
    const QStringList feats = controller_->availableEdgePairFeatureIds();
    if (feats.isEmpty()) {
        QMessageBox::information(
            this, "提示",
            "一对边距离测量需要一个一对边特征。\n请先添加“找一对边”工具，再创建测量项。");
        return;
    }
    ui::EdgePairMeasurementDialog dlg(feats, this);
    if (dlg.exec() != QDialog::Accepted) return;
    controller_->addEdgePairMeasurement(dlg.name(), dlg.feature(),
                                        dlg.nominal(), dlg.upperTol(), dlg.lowerTol(),
                                        dlg.unit());
}

void MainWindow::onEditMeasurement(const QString& measurementId) {
    domain::MeasurementItem item;
    if (!controller_->measurementItem(measurementId, &item)) {
        QMessageBox::warning(this, "编辑测量项", "找不到要编辑的测量项。");
        return;
    }

    const QString type = QString::fromStdString(item.measurementType);
    const auto save = [this, &item](const QString& name, const QString& measureType,
                                    const QStringList& features, double nominal,
                                    double upperTol, double lowerTol, const QString& unit) {
        item.measurementName = name.toStdString();
        item.measurementType = measureType.toStdString();
        item.inputFeatureIds.clear();
        for (const QString& feature : features) item.inputFeatureIds.push_back(feature.toStdString());
        item.nominalValue = nominal;
        item.upperTolerance = upperTol;
        item.lowerTolerance = lowerTol;
        item.unit = unit.toStdString();
        if (!controller_->updateMeasurementItem(item)) {
            QMessageBox::warning(this, "编辑测量项", "保存测量项失败。");
        }
    };

    if (type == QString::fromLatin1(constants::measure_type::LineLineDistance) ||
        type == QString::fromLatin1(constants::measure_type::LineAngle)) {
        ui::MeasurementDialog dlg(controller_->availableLineFeatureIds(), this,
                                  type == QString::fromLatin1(constants::measure_type::LineAngle));
        dlg.setItem(item);
        if (dlg.exec() == QDialog::Accepted) {
            save(dlg.name(), type, {dlg.feature1(), dlg.feature2()}, dlg.nominal(),
                 dlg.upperTol(), dlg.lowerTol(), dlg.unit());
        }
    } else if (type == QString::fromLatin1(constants::measure_type::CircleRadius) ||
               type == QString::fromLatin1(constants::measure_type::CircleDiameter)) {
        ui::CircleMeasurementDialog dlg(controller_->availableCircleFeatureIds(), this);
        dlg.setItem(item);
        if (dlg.exec() == QDialog::Accepted) {
            save(dlg.name(), dlg.measureType(), {dlg.feature()}, dlg.nominal(),
                 dlg.upperTol(), dlg.lowerTol(), dlg.unit());
        }
    } else if (type == QString::fromLatin1(constants::measure_type::CircleCenterDist) ||
               type == QString::fromLatin1(constants::measure_type::LineToCircleCenter)) {
        ui::DistanceMeasurementDialog dlg(controller_->availableLineFeatureIds(),
                                          controller_->availableCircleFeatureIds(), this);
        dlg.setItem(item);
        if (dlg.exec() == QDialog::Accepted) {
            save(dlg.name(), dlg.measureType(), {dlg.feature1(), dlg.feature2()}, dlg.nominal(),
                 dlg.upperTol(), dlg.lowerTol(), dlg.unit());
        }
    } else if (type == QString::fromLatin1(constants::measure_type::EdgePairDistance)) {
        ui::EdgePairMeasurementDialog dlg(controller_->availableEdgePairFeatureIds(), this);
        dlg.setItem(item);
        if (dlg.exec() == QDialog::Accepted) {
            save(dlg.name(), dlg.measureType(), {dlg.feature()}, dlg.nominal(),
                 dlg.upperTol(), dlg.lowerTol(), dlg.unit());
        }
    } else {
        QMessageBox::information(this, "编辑测量项", "该测量类型暂不支持编辑。");
    }
}

void MainWindow::onAbout() {
    QMessageBox::about(
        this, "关于",
        QString("<b>%1 %2</b><br><br>"
                "工业尺寸测量上位机（V0.5）<br>"
                "C++17 + Qt 6 + HALCON 25.11<br><br>"
                "找直线闭环：图像加载 → ROI 绘制 → 卡尺边缘提取 → 直线拟合 → 结果显示。<br>"
                "V0.2：两条找直线 → 线线距离计算 → OK/NG 判定。<br>"
                "V0.3：找圆工具（径向卡尺 + 圆拟合）→ 半径 / 直径测量 → OK/NG 判定。<br>"
                "V0.4：圆心距（圆 → 圆）与线到圆心距离（线 → 圆）测量 → OK/NG 判定。<br>"
                "V0.5：找一对边工具（成对卡尺 + 双线拟合）→ 一对边距离测量 → OK/NG 判定。")
            .arg(QString::fromStdString(std::string(config::AppName)))
            .arg(QString::fromStdString(std::string(config::AppVersion))));
}

bool MainWindow::confirmSaveIfModified() {
    if (!controller_->hasProject() || !controller_->isProjectModified()) return true;
    const auto choice = QMessageBox::warning(
        this, "未保存的项目修改",
        QString("项目“%1”有未保存的修改。是否先保存？").arg(controller_->projectName()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    if (choice == QMessageBox::Save) return controller_->saveProjectNow();
    return choice == QMessageBox::Discard;
}

void MainWindow::updateProjectWindowTitle() {
    QString title = QString::fromStdString(std::string(config::AppName) + " " + config::AppVersion);
    if (controller_->hasProject()) {
        title += " - 项目：" + controller_->projectName();
        if (controller_->isProjectModified()) title += " *";
    }
    setWindowTitle(title);
}

void MainWindow::addRecentProject(const QString& projectDir) {
    const QString normalized = QDir(projectDir).absolutePath();
    QSettings settings("VisionMeasureApp", "VisionMeasureApp");
    QStringList projects = settings.value("recentProjects").toStringList();
    projects.removeAll(normalized);
    projects.prepend(normalized);
    constexpr int kMaxRecentProjects = 8;
    while (projects.size() > kMaxRecentProjects) projects.removeLast();
    settings.setValue("recentProjects", projects);
    refreshRecentProjectsMenu();
}

void MainWindow::refreshRecentProjectsMenu() {
    if (!recentProjectsMenu_) return;
    recentProjectsMenu_->clear();
    QSettings settings("VisionMeasureApp", "VisionMeasureApp");
    QStringList projects = settings.value("recentProjects").toStringList();
    QStringList existing;
    for (const QString& projectDir : projects) {
        const QString projectFile = QDir(projectDir).filePath(QString::fromUtf8(config::ProjectFileName));
        if (!QFileInfo::exists(projectFile)) continue;
        existing.append(projectDir);
        auto* action = recentProjectsMenu_->addAction(QDir(projectDir).dirName());
        action->setToolTip(projectDir);
        connect(action, &QAction::triggered, this,
                [this, projectDir] { openRecentProject(projectDir); });
    }
    if (existing != projects) settings.setValue("recentProjects", existing);
    if (existing.isEmpty()) {
        auto* empty = recentProjectsMenu_->addAction("暂无最近项目");
        empty->setEnabled(false);
        return;
    }
    recentProjectsMenu_->addSeparator();
    auto* clear = recentProjectsMenu_->addAction("清空最近项目");
    connect(clear, &QAction::triggered, this, [this] {
        QSettings settings("VisionMeasureApp", "VisionMeasureApp");
        settings.remove("recentProjects");
        refreshRecentProjectsMenu();
    });
}

void MainWindow::openRecentProject(const QString& projectDir) {
    if (!confirmSaveIfModified()) return;
    controller_->openProject(projectDir);
    if (controller_->projectDir() == projectDir) addRecentProject(projectDir);
}

void MainWindow::showEvent(QShowEvent* e) {
    QMainWindow::showEvent(e);
    // 首次显示、布局稳定后捕获一次默认停靠布局，供“恢复默认布局”还原
    if (!defaultLayoutCaptured_) {
        defaultLayoutCaptured_ = true;
        QMetaObject::invokeMethod(this, [this] {
            defaultLayoutState_ = saveState();
        }, Qt::QueuedConnection);
    }
}

void MainWindow::closeEvent(QCloseEvent* e) {
    if (confirmSaveIfModified()) e->accept();
    else e->ignore();
}

void MainWindow::onRestoreDefaultLayout() {
    if (defaultLayoutState_.isEmpty()) return;
    restoreState(defaultLayoutState_);
    statusBar()->showMessage("已恢复默认布局", 5000);
}

} // namespace app
