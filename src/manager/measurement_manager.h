#pragma once
#include <vector>
#include "domain/measurement_types.h"
#include "feature_manager.h"

// ============================================================================
// measurement_manager.h —— 测量项管理（设计文档 8.5 / 4.4）
// 根据 measurement_items 创建测量项；执行时从 FeatureManager 读几何特征，
// 调用 GeometryCalculator 计算，再由 JudgeEngine 判定 OK/NG。
// 测量项不直接处理图像（只依赖几何特征）。V0.1 预留并可运行线线距离。
// ============================================================================
namespace manager {

class MeasurementManager {
public:
    void clear();
    void setItems(const std::vector<domain::MeasurementItem>& items) { items_ = items; }
    const std::vector<domain::MeasurementItem>& items() const { return items_; }

    // 追加一个测量项（UI 添加时用）
    void addItem(const domain::MeasurementItem& item) { items_.push_back(item); }

    // 按测量项 ID 删除；返回是否删除成功
    bool removeItem(const std::string& measurementId);
    // 按 ID 原地更新，确保项目中测量项的稳定 ID 不变。
    bool updateItem(const domain::MeasurementItem& item);

    // 运行单个测量项
    domain::MeasurementResult run(const domain::MeasurementItem& item, const FeatureManager& fm) const;

    // 运行所有启用的测量项
    std::vector<domain::MeasurementResult> runAll(const FeatureManager& fm) const;

private:
    std::vector<domain::MeasurementItem> items_;
};

} // namespace manager
