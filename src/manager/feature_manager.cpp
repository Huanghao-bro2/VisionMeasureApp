#include "feature_manager.h"

namespace manager {

void FeatureManager::clear() {
    lines_.clear();
    circles_.clear();
    edgePairs_.clear();
}

void FeatureManager::setLine(const std::string& featureId, const domain::Line2D& line) {
    lines_[featureId] = line;
}

bool FeatureManager::hasLine(const std::string& featureId) const {
    return lines_.find(featureId) != lines_.end();
}

domain::Line2D FeatureManager::getLine(const std::string& featureId, bool* found) const {
    auto it = lines_.find(featureId);
    if (it == lines_.end()) {
        if (found) *found = false;
        return domain::Line2D{};
    }
    if (found) *found = true;
    return it->second;
}

void FeatureManager::setCircle(const std::string& featureId, const domain::Circle2D& circle) {
    circles_[featureId] = circle;
}

bool FeatureManager::hasCircle(const std::string& featureId) const {
    return circles_.find(featureId) != circles_.end();
}

domain::Circle2D FeatureManager::getCircle(const std::string& featureId, bool* found) const {
    auto it = circles_.find(featureId);
    if (it == circles_.end()) {
        if (found) *found = false;
        return domain::Circle2D{};
    }
    if (found) *found = true;
    return it->second;
}

void FeatureManager::setEdgePair(const std::string& featureId, const domain::EdgePair2D& edgePair) {
    edgePairs_[featureId] = edgePair;
}

bool FeatureManager::hasEdgePair(const std::string& featureId) const {
    return edgePairs_.find(featureId) != edgePairs_.end();
}

domain::EdgePair2D FeatureManager::getEdgePair(const std::string& featureId, bool* found) const {
    auto it = edgePairs_.find(featureId);
    if (it == edgePairs_.end()) {
        if (found) *found = false;
        return domain::EdgePair2D{};
    }
    if (found) *found = true;
    return it->second;
}

bool FeatureManager::removeFeature(const std::string& featureId) {
    const bool removedLine     = lines_.erase(featureId) > 0;
    const bool removedCircle   = circles_.erase(featureId) > 0;
    const bool removedEdgePair = edgePairs_.erase(featureId) > 0;
    return removedLine || removedCircle || removedEdgePair;
}

} // namespace manager
