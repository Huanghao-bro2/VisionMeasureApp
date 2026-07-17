#pragma once
#include <string>
#include <unordered_map>
#include "domain/geometry_types.h"

// ============================================================================
// feature_manager.h —— 几何特征存储（设计文档 14）
// 保存工具输出的几何特征。V0.1 至少支持 Line2D，后续扩展 Circle2D 等。
// 测量项通过 featureId 读取特征进行尺寸计算，不直接依赖图像。
// ============================================================================
namespace manager {

class FeatureManager {
public:
    // 清空所有特征（切换项目 / 重新运行前）
    void clear();

    // 添加/设置直线特征
    void setLine(const std::string& featureId, const domain::Line2D& line);

    bool hasLine(const std::string& featureId) const;

    // 获取直线特征；不存在时返回默认 Line2D（found=false）
    domain::Line2D getLine(const std::string& featureId, bool* found = nullptr) const;

    // 添加/设置圆特征（V0.3）
    void setCircle(const std::string& featureId, const domain::Circle2D& circle);

    bool hasCircle(const std::string& featureId) const;

    // 获取圆特征；不存在时返回默认 Circle2D（found=false）
    domain::Circle2D getCircle(const std::string& featureId, bool* found = nullptr) const;

    // 添加/设置一对边特征（V0.5）
    void setEdgePair(const std::string& featureId, const domain::EdgePair2D& edgePair);

    bool hasEdgePair(const std::string& featureId) const;

    // 获取一对边特征；不存在时返回默认 EdgePair2D（found=false）
    domain::EdgePair2D getEdgePair(const std::string& featureId, bool* found = nullptr) const;

    // 删除特征
    bool removeFeature(const std::string& featureId);

    size_t lineCount()     const { return lines_.size(); }
    size_t circleCount()   const { return circles_.size(); }
    size_t edgePairCount() const { return edgePairs_.size(); }

private:
    std::unordered_map<std::string, domain::Line2D>     lines_;
    std::unordered_map<std::string, domain::Circle2D>   circles_;
    std::unordered_map<std::string, domain::EdgePair2D> edgePairs_;
};

} // namespace manager
