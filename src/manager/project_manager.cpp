#include "project_manager.h"
#include "storage/project_storage.h"
#include "common/app_logger.h"
#include "common/constants.h"
#include <QUuid>
#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace manager {

void ProjectManager::syncIdGenerator() {
    idGen_.reset();
    for (const auto& t : config_.toolConfigs) {
        idGen_.sync(t.toolId);
        idGen_.sync(t.outputFeatureId);
    }
    for (const auto& m : config_.measurementItems)
        idGen_.sync(m.measurementId);
}

bool ProjectManager::newProject(const QString& projectDir, const domain::ProjectConfig& meta, QString& err) {
    config_ = meta;
    if (config_.projectId.empty())
        config_.projectId = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
    config_.toolConfigs.clear();
    config_.measurementItems.clear();

    QString e;
    if (!storage::ProjectStorage::saveProject(projectDir, config_, e)) {
        err = e;
        LOG_ERROR("新建项目失败：" + err.toStdString());
        return false;
    }
    projectDir_ = projectDir;
    hasProject_ = true;
    modified_   = false;
    idGen_.reset();
    LOG_INFO("已新建项目：" + config_.projectName + "（" + projectDir.toStdString() + "）");
    return true;
}

bool ProjectManager::openProject(const QString& projectDir, QString& err) {
    domain::ProjectConfig cfg;
    QString e;
    if (!storage::ProjectStorage::loadProject(projectDir, cfg, e)) {
        err = e; // 读取失败不覆盖当前项目数据（设计文档 18.2）
        LOG_ERROR("打开项目失败：" + err.toStdString());
        return false;
    }
    config_     = std::move(cfg);
    projectDir_ = projectDir;
    hasProject_ = true;
    modified_   = false;
    syncIdGenerator();
    LOG_INFO("已打开项目：" + config_.projectName + "（工具数=" +
             std::to_string(config_.toolConfigs.size()) + "）");
    return true;
}

bool ProjectManager::saveProject(QString& err) {
    if (!hasProject_) {
        err = QStringLiteral("当前没有打开的项目");
        return false;
    }
    if (!storage::ProjectStorage::saveProject(projectDir_, config_, err)) {
        LOG_ERROR("保存项目失败：" + err.toStdString());
        return false;
    }
    modified_ = false;
    LOG_INFO("已保存项目：" + projectDir_.toStdString());
    return true;
}

bool ProjectManager::saveProjectAs(const QString& newDir, QString& err) {
    if (!storage::ProjectStorage::saveProject(newDir, config_, err)) {
        LOG_ERROR("另存为失败：" + err.toStdString());
        return false;
    }
    // 模板模型属于项目资源；project.json 中保存的是相对 models/ 路径，另存为时一并复制。
    for (const auto& tool : config_.toolConfigs) {
        if (tool.toolType != constants::tool_type::TemplateMatch || tool.templateMatchParams.modelFile.empty()) continue;
        const QString relative = QString::fromStdString(tool.templateMatchParams.modelFile);
        const QString source = QDir(projectDir_).filePath(relative);
        const QString target = QDir(newDir).filePath(relative);
        if (!QFileInfo::exists(source)) continue; // 尚未示教的模板无需复制
        if (!QDir().mkpath(QFileInfo(target).absolutePath())) {
            err = QStringLiteral("无法创建模板模型目录：%1").arg(QFileInfo(target).absolutePath());
            return false;
        }
        QFile::remove(target);
        if (!QFile::copy(source, target)) {
            err = QStringLiteral("无法复制模板模型：%1").arg(relative);
            return false;
        }
    }
    projectDir_ = newDir;
    modified_   = false;
    LOG_INFO("已另存为项目：" + newDir.toStdString());
    return true;
}

void ProjectManager::closeProject() {
    config_ = domain::ProjectConfig{};
    projectDir_.clear();
    hasProject_ = false;
    modified_   = false;
    idGen_.reset();
    LOG_INFO("已关闭项目");
}

} // namespace manager
