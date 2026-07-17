#pragma once
#include <string>
#include <unordered_map>

// ============================================================================
// id_generator.h —— ID 生成器（设计文档 4.5）
// 规则：<前缀>_<3位自增序号>，如 LineTool_001 / Line_001 / Measure_001
// 项目内唯一；加载项目时用 sync() 把计数器推进到已用最大值之后，避免冲突。
// ============================================================================
namespace common {

class IdGenerator {
public:
    // 生成下一个 ID，如 prefix="Line" -> "Line_001"
    std::string next(const std::string& prefix);

    // 加载项目时同步：若 existingId 形如 prefix_NNN，则把 prefix 计数器
    // 推进到 >= NNN，保证后续 next() 不与已有 ID 冲突。
    void sync(const std::string& existingId);

    // 清空所有计数器（切换项目时调用）
    void reset();

private:
    std::unordered_map<std::string, int> counters_;
};

} // namespace common
