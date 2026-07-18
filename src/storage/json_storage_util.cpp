#include "json_storage_util.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>
#include <QSaveFile>
#include <QString>
#include "common/constants.h"

namespace storage {

using domain::RoiData;
using domain::LineToolParams;
using domain::CircleRoiData;
using domain::CircleToolParams;
using domain::EdgePairToolParams;
using domain::TemplateMatchToolParams;
using domain::ToolConfig;
using domain::MeasurementItem;
using domain::ProjectConfig;

// -------- ROI --------
QJsonObject JsonStorageUtil::roiToJson(const RoiData& roi) {
    QJsonObject o;
    o["center_row"] = roi.centerRow;
    o["center_col"] = roi.centerCol;
    o["phi"]        = roi.phi;
    o["length1"]    = roi.length1;
    o["length2"]    = roi.length2;
    return o;
}

RoiData JsonStorageUtil::roiFromJson(const QJsonObject& o) {
    RoiData roi;
    roi.centerRow = o.value("center_row").toDouble();
    roi.centerCol = o.value("center_col").toDouble();
    roi.phi       = o.value("phi").toDouble();
    roi.length1   = o.value("length1").toDouble(100.0);
    roi.length2   = o.value("length2").toDouble(20.0);
    // 有几何尺寸即视为有效 ROI
    roi.isValid = (roi.length1 > 0.0 && roi.length2 > 0.0);
    return roi;
}

// -------- LineToolParams（不含 roi）--------
QJsonObject JsonStorageUtil::paramsToJson(const LineToolParams& p) {
    QJsonObject o;
    o["caliper_count"]        = p.caliperCount;
    o["caliper_length"]       = p.caliperLength;
    o["caliper_width"]        = p.caliperWidth;
    o["sigma"]                = p.sigma;
    o["threshold"]            = p.threshold;
    o["transition"]           = QString::fromStdString(p.transition);
    o["select"]               = QString::fromStdString(p.select);
    o["max_fit_error"]        = p.maxFitError;
    o["min_edge_point_count"] = p.minEdgePointCount;
    return o;
}

LineToolParams JsonStorageUtil::paramsFromJson(const QJsonObject& o) {
    LineToolParams p;
    p.caliperCount      = o.value("caliper_count").toInt(50);
    p.caliperLength     = o.value("caliper_length").toDouble(60.0);
    p.caliperWidth      = o.value("caliper_width").toDouble(10.0);
    p.sigma             = o.value("sigma").toDouble(1.5);
    p.threshold         = o.value("threshold").toDouble(30.0);
    p.transition        = o.value("transition").toString("all").toStdString();
    p.select            = o.value("select").toString("strongest").toStdString();
    p.maxFitError       = o.value("max_fit_error").toDouble(2.0);
    p.minEdgePointCount = o.value("min_edge_point_count").toInt(6);
    return p;
}

// -------- 圆 ROI（圆心 + 标称半径）--------
QJsonObject JsonStorageUtil::circleRoiToJson(const CircleRoiData& roi) {
    QJsonObject o;
    o["center_row"] = roi.centerRow;
    o["center_col"] = roi.centerCol;
    o["radius"]     = roi.radius;
    return o;
}

CircleRoiData JsonStorageUtil::circleRoiFromJson(const QJsonObject& o) {
    CircleRoiData roi;
    roi.centerRow = o.value("center_row").toDouble();
    roi.centerCol = o.value("center_col").toDouble();
    roi.radius    = o.value("radius").toDouble(50.0);
    roi.isValid   = (roi.radius > 0.0);
    return roi;
}

// -------- CircleToolParams（含圆 ROI）--------
QJsonObject JsonStorageUtil::circleParamsToJson(const CircleToolParams& p) {
    QJsonObject o;
    o["roi"]                  = circleRoiToJson(p.roi);
    o["caliper_count"]        = p.caliperCount;
    o["caliper_length"]       = p.caliperLength;
    o["caliper_width"]        = p.caliperWidth;
    o["sigma"]                = p.sigma;
    o["threshold"]            = p.threshold;
    o["transition"]           = QString::fromStdString(p.transition);
    o["select"]               = QString::fromStdString(p.select);
    o["max_fit_error"]        = p.maxFitError;
    o["min_edge_point_count"] = p.minEdgePointCount;
    return o;
}

CircleToolParams JsonStorageUtil::circleParamsFromJson(const QJsonObject& o) {
    CircleToolParams p;
    p.roi               = circleRoiFromJson(o.value("roi").toObject());
    p.caliperCount      = o.value("caliper_count").toInt(50);
    p.caliperLength     = o.value("caliper_length").toDouble(40.0);
    p.caliperWidth      = o.value("caliper_width").toDouble(10.0);
    p.sigma             = o.value("sigma").toDouble(1.5);
    p.threshold         = o.value("threshold").toDouble(30.0);
    p.transition        = o.value("transition").toString("all").toStdString();
    p.select            = o.value("select").toString("strongest").toStdString();
    p.maxFitError       = o.value("max_fit_error").toDouble(2.0);
    p.minEdgePointCount = o.value("min_edge_point_count").toInt(6);
    return p;
}

// -------- EdgePairToolParams（含旋转矩形 ROI）--------
QJsonObject JsonStorageUtil::edgePairParamsToJson(const EdgePairToolParams& p) {
    QJsonObject o;
    o["roi"]                  = roiToJson(p.roi);
    o["caliper_count"]        = p.caliperCount;
    o["caliper_length"]       = p.caliperLength;
    o["caliper_width"]        = p.caliperWidth;
    o["sigma"]                = p.sigma;
    o["threshold"]            = p.threshold;
    o["transition"]           = QString::fromStdString(p.transition);
    o["select"]               = QString::fromStdString(p.select);
    o["max_fit_error"]        = p.maxFitError;
    o["min_edge_point_count"] = p.minEdgePointCount;
    return o;
}

EdgePairToolParams JsonStorageUtil::edgePairParamsFromJson(const QJsonObject& o) {
    EdgePairToolParams p;
    p.roi               = roiFromJson(o.value("roi").toObject());
    p.caliperCount      = o.value("caliper_count").toInt(50);
    p.caliperLength     = o.value("caliper_length").toDouble(60.0);
    p.caliperWidth      = o.value("caliper_width").toDouble(10.0);
    p.sigma             = o.value("sigma").toDouble(1.5);
    p.threshold         = o.value("threshold").toDouble(30.0);
    p.transition        = o.value("transition").toString("all").toStdString();
    p.select            = o.value("select").toString("all").toStdString();
    p.maxFitError       = o.value("max_fit_error").toDouble(2.0);
    p.minEdgePointCount = o.value("min_edge_point_count").toInt(6);
    return p;
}

QJsonObject JsonStorageUtil::templateMatchParamsToJson(const TemplateMatchToolParams& p) {
    QJsonObject o;
    o["roi"] = roiToJson(p.roi);
    o["model_file"] = QString::fromStdString(p.modelFile);
    o["angle_start"] = p.angleStart;
    o["angle_extent"] = p.angleExtent;
    o["min_score"] = p.minScore;
    o["num_levels"] = p.numLevels;
    o["metric"] = QString::fromStdString(p.metric);
    o["min_contrast"] = p.minContrast;
    o["greediness"] = p.greediness;
    o["sub_pixel"] = QString::fromStdString(p.subPixel);
    return o;
}

TemplateMatchToolParams JsonStorageUtil::templateMatchParamsFromJson(const QJsonObject& o) {
    TemplateMatchToolParams p;
    p.roi = roiFromJson(o.value("roi").toObject());
    p.modelFile = o.value("model_file").toString().toStdString();
    p.angleStart = o.value("angle_start").toDouble(-0.35);
    p.angleExtent = o.value("angle_extent").toDouble(0.70);
    p.minScore = o.value("min_score").toDouble(0.65);
    p.numLevels = o.value("num_levels").toInt(0);
    p.metric = o.value("metric").toString("use_polarity").toStdString();
    p.minContrast = o.value("min_contrast").toInt(0);
    p.greediness = o.value("greediness").toDouble(0.90);
    p.subPixel = o.value("sub_pixel").toString("least_squares").toStdString();
    return p;
}

// -------- ToolConfig --------
QJsonObject JsonStorageUtil::toolToJson(const ToolConfig& t) {
    QJsonObject o;
    o["tool_id"]           = QString::fromStdString(t.toolId);
    o["tool_name"]         = QString::fromStdString(t.toolName);
    o["tool_type"]         = QString::fromStdString(t.toolType);
    o["enabled"]           = t.enabled;
    o["output_feature_id"] = QString::fromStdString(t.outputFeatureId);
    o["reference_tool_id"] = QString::fromStdString(t.referenceToolId);
    if (t.toolType == constants::tool_type::CircleMeasure) {
        // 圆工具：权威 ROI（圆心+半径）随 circle_params 一并写出
        o["circle_params"] = circleParamsToJson(t.circleParams);
    } else if (t.toolType == constants::tool_type::EdgePairMeasure) {
        // 一对边工具：权威 ROI（旋转矩形）随 edge_pair_params 一并写出
        o["edge_pair_params"] = edgePairParamsToJson(t.edgePairParams);
    } else if (t.toolType == constants::tool_type::TemplateMatch) {
        o["template_match_params"] = templateMatchParamsToJson(t.templateMatchParams);
    } else {
        o["roi"]    = roiToJson(t.roi);       // 权威 ROI
        o["params"] = paramsToJson(t.params); // 参数（不含 roi）
    }
    return o;
}

ToolConfig JsonStorageUtil::toolFromJson(const QJsonObject& o) {
    ToolConfig t;
    t.toolId          = o.value("tool_id").toString().toStdString();
    t.toolName        = o.value("tool_name").toString().toStdString();
    t.toolType        = o.value("tool_type").toString().toStdString();
    t.enabled         = o.value("enabled").toBool(true);
    t.outputFeatureId = o.value("output_feature_id").toString().toStdString();
    t.referenceToolId = o.value("reference_tool_id").toString().toStdString();
    if (t.toolType == constants::tool_type::CircleMeasure) {
        t.circleParams = circleParamsFromJson(o.value("circle_params").toObject());
    } else if (t.toolType == constants::tool_type::EdgePairMeasure) {
        t.edgePairParams = edgePairParamsFromJson(o.value("edge_pair_params").toObject());
    } else if (t.toolType == constants::tool_type::TemplateMatch) {
        t.templateMatchParams = templateMatchParamsFromJson(o.value("template_match_params").toObject());
    } else {
        t.roi        = roiFromJson(o.value("roi").toObject());
        t.params     = paramsFromJson(o.value("params").toObject());
        t.params.roi = t.roi; // 同步：工具通过 params.roi 使用 ROI（FIX-1）
    }
    return t;
}

// -------- MeasurementItem --------
QJsonObject JsonStorageUtil::measureToJson(const MeasurementItem& m) {
    QJsonObject o;
    o["measurement_id"]   = QString::fromStdString(m.measurementId);
    o["measurement_name"] = QString::fromStdString(m.measurementName);
    o["measurement_type"] = QString::fromStdString(m.measurementType);
    QJsonArray ids;
    for (const auto& id : m.inputFeatureIds)
        ids.append(QString::fromStdString(id));
    o["input_feature_ids"] = ids;
    o["nominal_value"]     = m.nominalValue;
    o["upper_tolerance"]   = m.upperTolerance;
    o["lower_tolerance"]   = m.lowerTolerance;
    o["unit"]              = QString::fromStdString(m.unit);
    o["enabled"]           = m.enabled;
    return o;
}

MeasurementItem JsonStorageUtil::measureFromJson(const QJsonObject& o) {
    MeasurementItem m;
    m.measurementId   = o.value("measurement_id").toString().toStdString();
    m.measurementName = o.value("measurement_name").toString().toStdString();
    m.measurementType = o.value("measurement_type").toString().toStdString();
    for (const auto& v : o.value("input_feature_ids").toArray())
        m.inputFeatureIds.push_back(v.toString().toStdString());
    m.nominalValue   = o.value("nominal_value").toDouble();
    m.upperTolerance = o.value("upper_tolerance").toDouble();
    m.lowerTolerance = o.value("lower_tolerance").toDouble();
    m.unit           = o.value("unit").toString("px").toStdString();
    m.enabled        = o.value("enabled").toBool(true);
    return m;
}

// -------- ProjectConfig --------
QJsonObject JsonStorageUtil::toJson(const ProjectConfig& cfg) {
    QJsonObject o;
    o["project_id"]    = QString::fromStdString(cfg.projectId);
    o["project_name"]  = QString::fromStdString(cfg.projectName);
    o["project_type"]  = QString::fromStdString(cfg.projectType);
    o["material_code"] = QString::fromStdString(cfg.materialCode);
    o["description"]   = QString::fromStdString(cfg.description);
    o["unit"]          = QString::fromStdString(cfg.unit);
    o["version"]       = QString::fromStdString(cfg.version);

    QJsonArray tools;
    for (const auto& t : cfg.toolConfigs)
        tools.append(toolToJson(t));
    o["tool_configs"] = tools;

    QJsonArray measures;
    for (const auto& m : cfg.measurementItems)
        measures.append(measureToJson(m));
    o["measurement_items"] = measures;
    return o;
}

ProjectConfig JsonStorageUtil::fromJson(const QJsonObject& obj) {
    ProjectConfig cfg;
    cfg.projectId    = obj.value("project_id").toString().toStdString();
    cfg.projectName  = obj.value("project_name").toString().toStdString();
    cfg.projectType  = obj.value("project_type").toString().toStdString();
    cfg.materialCode = obj.value("material_code").toString().toStdString();
    cfg.description  = obj.value("description").toString().toStdString();
    cfg.unit         = obj.value("unit").toString("px").toStdString();
    cfg.version      = obj.value("version").toString("1.0.0").toStdString();

    for (const auto& v : obj.value("tool_configs").toArray())
        cfg.toolConfigs.push_back(toolFromJson(v.toObject()));
    for (const auto& v : obj.value("measurement_items").toArray())
        cfg.measurementItems.push_back(measureFromJson(v.toObject()));
    return cfg;
}

// -------- 文件读写 --------
bool JsonStorageUtil::readJsonFile(const QString& path, QJsonObject& out, QString& err) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        err = QStringLiteral("无法打开文件：%1").arg(path);
        return false;
    }
    const QByteArray data = f.readAll();
    f.close();

    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(data, &pe);
    if (pe.error != QJsonParseError::NoError) {
        err = QStringLiteral("JSON 解析错误：%1").arg(pe.errorString());
        return false;
    }
    if (!doc.isObject()) {
        err = QStringLiteral("JSON 根节点不是对象");
        return false;
    }
    out = doc.object();
    return true;
}

bool JsonStorageUtil::writeJsonFile(const QString& path, const QJsonObject& obj, QString& err) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        err = QStringLiteral("无法写入文件：%1").arg(path);
        return false;
    }
    const QJsonDocument doc(obj);
    if (f.write(doc.toJson(QJsonDocument::Indented)) < 0 || !f.commit()) {
        err = QStringLiteral("无法提交项目文件：%1").arg(path);
        return false;
    }
    return true;
}

} // namespace storage
