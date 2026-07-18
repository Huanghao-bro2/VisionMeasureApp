#include "project_storage.h"
#include "json_storage_util.h"
#include "common/app_config.h"
#include <QDir>
#include <QFileInfo>

namespace storage {

QString ProjectStorage::projectJsonPath(const QString& projectDir) {
    return QDir(projectDir).filePath(app::config::ProjectFileName);
}

bool ProjectStorage::createProjectDirs(const QString& projectDir, QString& err) {
    QDir dir(projectDir);
    if (!dir.mkpath(".")) {
        err = QStringLiteral("无法创建项目目录：%1").arg(projectDir);
        return false;
    }
    // 子目录 images / logs / results / models
    for (const char* sub : { app::config::DirImages, app::config::DirLogs,
                             app::config::DirResults, app::config::DirModels }) {
        if (!dir.mkpath(QString::fromUtf8(sub))) {
            err = QStringLiteral("无法创建子目录：%1").arg(QString::fromUtf8(sub));
            return false;
        }
    }
    return true;
}

bool ProjectStorage::loadProject(const QString& projectDir, domain::ProjectConfig& out, QString& err) {
    const QString path = projectJsonPath(projectDir);
    if (!QFileInfo::exists(path)) {
        err = QStringLiteral("项目文件不存在：%1").arg(path);
        return false;
    }
    QJsonObject obj;
    if (!JsonStorageUtil::readJsonFile(path, obj, err))
        return false; // err 已填充（打开失败 / JSON 解析错误）

    out = JsonStorageUtil::fromJson(obj);
    if (out.projectId.empty() && out.projectName.empty()) {
        err = QStringLiteral("project.json 缺少必要字段(project_id/project_name)");
        return false;
    }
    return true;
}

bool ProjectStorage::saveProject(const QString& projectDir, const domain::ProjectConfig& cfg, QString& err) {
    // 确保目录结构存在（不覆盖已有数据）
    if (!createProjectDirs(projectDir, err))
        return false;

    const QJsonObject obj = JsonStorageUtil::toJson(cfg);
    const QString path = projectJsonPath(projectDir);
    return JsonStorageUtil::writeJsonFile(path, obj, err);
}

} // namespace storage
