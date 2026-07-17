#pragma once
#include <QString>
#include "domain/project_types.h"
#include "common/id_generator.h"

// ============================================================================
// project_manager.h —— 项目管理（设计文档 11.1）
// 负责新建/打开/保存/另存为/关闭当前项目、修改标志、ID 生成器同步。
// 跨模块的清理与工具重建由 VisionController 协调（设计文档 8.1）。
// ============================================================================
namespace manager {

class ProjectManager {
public:
    bool hasProject() const { return hasProject_; }
    bool isModified() const { return modified_; }
    void setModified(bool m) { modified_ = m; }

    const domain::ProjectConfig& config() const { return config_; }
    domain::ProjectConfig&       mutableConfig() { return config_; }
    QString projectDir() const { return projectDir_; }

    common::IdGenerator& idGenerator() { return idGen_; }


    // 新建项目：写入目录结构与 project.json
    bool newProject(const QString& projectDir, const domain::ProjectConfig& meta, QString& err);

    // 打开项目：读取 project.json 并同步 ID 生成器
    bool openProject(const QString& projectDir, QString& err);

    // 保存到当前目录（保存前 VisionController 应先把最新工具配置写入 mutableConfig）
    bool saveProject(QString& err);

    // 另存为到新目录
    bool saveProjectAs(const QString& newDir, QString& err);

    // 关闭并复位
    void closeProject();

private:
    // 用已有 ID 推进 ID 生成器计数，避免新建 ID 冲突
    void syncIdGenerator();

    domain::ProjectConfig config_;
    QString               projectDir_;
    bool                  hasProject_ = false;
    bool                  modified_   = false;
    common::IdGenerator   idGen_;
};

} // namespace manager
