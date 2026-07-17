#pragma once
#include <QString>
#include "domain/project_types.h"

// ============================================================================
// project_storage.h —— 项目读写与目录管理（设计文档 11.2）
// 负责创建项目目录(images/logs/results)、读写 project.json、异常处理。
// ============================================================================
namespace storage {

class ProjectStorage {
public:
    // 从项目目录加载 project.json 到 ProjectConfig
    static bool loadProject(const QString& projectDir, domain::ProjectConfig& out, QString& err);

    // 保存 ProjectConfig 到项目目录（自动创建子目录）
    static bool saveProject(const QString& projectDir, const domain::ProjectConfig& cfg, QString& err);

    // 创建项目目录及 images/logs/results 子目录
    static bool createProjectDirs(const QString& projectDir, QString& err);

    // project.json 完整路径
    static QString projectJsonPath(const QString& projectDir);

};

} // namespace storage
