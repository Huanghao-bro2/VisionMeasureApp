#pragma once
#include <memory>
#include "tools/i_vision_tool.h"

namespace tools {

class ToolFactory {
public:
    // 项目配置到运行时工具的唯一创建入口。
    static std::unique_ptr<IVisionTool> create(const domain::ToolConfig& config);
};

} // namespace tools
