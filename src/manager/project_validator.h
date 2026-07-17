#pragma once
#include <QStringList>
#include "domain/project_types.h"

namespace manager {

// 校验项目配置的结构完整性；不修改数据，供打开与运行前检查复用。
class ProjectValidator {
public:
    static QStringList validate(const domain::ProjectConfig& config);
};

} // namespace manager
