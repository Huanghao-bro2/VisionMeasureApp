#include "project_manager.h"
#include "storage/project_storage.h"
#include "common/app_logger.h"
#include <QUuid>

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
