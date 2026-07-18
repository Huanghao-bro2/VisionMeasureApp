#pragma once
#include <QJsonObject>
#include <QString>
#include "domain/project_types.h"

// ============================================================================
// json_storage_util.h —— JSON 读写与 ProjectConfig 序列化（设计文档 8.7 / 10.1）
// C++ 成员用小驼峰，JSON 键用 snake_case，在此统一映射。
// 依赖 Qt Core（QJson*）。ToolConfig.roi 为权威 ROI，params 不含 roi；
// 加载时把 roi 同步进 params.roi，供工具使用（解决 FIX-1 冗余）。
// ============================================================================
namespace storage {

class JsonStorageUtil {
public:
    // ProjectConfig <-> QJsonObject
    static QJsonObject           toJson(const domain::ProjectConfig& cfg);
    static domain::ProjectConfig fromJson(const QJsonObject& obj);

    // 文件读写（已处理异常，返回 false 时填充 err）
    static bool readJsonFile(const QString& path, QJsonObject& out, QString& err);
    static bool writeJsonFile(const QString& path, const QJsonObject& obj, QString& err);

private:
    static QJsonObject roiToJson(const domain::RoiData& roi);
    static domain::RoiData roiFromJson(const QJsonObject& o);

    static QJsonObject paramsToJson(const domain::LineToolParams& p);
    static domain::LineToolParams paramsFromJson(const QJsonObject& o);

    static QJsonObject circleRoiToJson(const domain::CircleRoiData& roi);
    static domain::CircleRoiData circleRoiFromJson(const QJsonObject& o);

    static QJsonObject circleParamsToJson(const domain::CircleToolParams& p);
    static domain::CircleToolParams circleParamsFromJson(const QJsonObject& o);

    static QJsonObject edgePairParamsToJson(const domain::EdgePairToolParams& p);
    static domain::EdgePairToolParams edgePairParamsFromJson(const QJsonObject& o);
    static QJsonObject templateMatchParamsToJson(const domain::TemplateMatchToolParams& p);
    static domain::TemplateMatchToolParams templateMatchParamsFromJson(const QJsonObject& o);

    static QJsonObject toolToJson(const domain::ToolConfig& t);
    static domain::ToolConfig toolFromJson(const QJsonObject& o);

    static QJsonObject measureToJson(const domain::MeasurementItem& m);
    static domain::MeasurementItem measureFromJson(const QJsonObject& o);
};

} // namespace storage
