#include "edge_pair_measure_tool.h"
#include "tool_context.h"
#include "manager/image_manager.h"
#include "manager/feature_manager.h"
#include "halcon/halcon_exception_util.h"
#include "common/constants.h"
#include "common/app_logger.h"
#include "domain/roi_transform.h"

#include "HalconCpp.h"
#include <cmath>
#include <vector>

using namespace HalconCpp;

namespace tools {

namespace {
constexpr double kPi = 3.14159265358979323846;

// 由一组边缘点拟合直线（GenContourPolygonXld + FitLineContourXld）。
// 成功返回 true 并填充 out（含归一化一般式 a,b,c、显示用起止点、方向角、拟合误差）。
bool fitLineFromPoints(const std::vector<domain::Point2D>& pts, domain::Line2D& out) {
    if (pts.size() < 2) return false;

    HTuple rowsT, colsT;
    for (const auto& p : pts) { rowsT.Append(p.row); colsT.Append(p.col); }
    HObject contour;
    GenContourPolygonXld(&contour, rowsT, colsT);

    HTuple rB, cB, rE, cE, nr, nc, distFit;
    FitLineContourXld(contour, "tukey", -1, 0, 5, 2.0,
                      &rB, &cB, &rE, &cE, &nr, &nc, &distFit);
    if (rB.Length() <= 0) return false;

    // 法向量 (nr,nc) → 一般式 a*col + b*row + c = 0（归一化 a^2+b^2=1）
    double a = nc[0].D();  // col 系数
    double b = nr[0].D();  // row 系数
    double norm = std::sqrt(a * a + b * b);
    if (norm > 1e-12) { a /= norm; b /= norm; }

    const double rowBegin = rB[0].D(), colBegin = cB[0].D();
    const double rowEnd   = rE[0].D(), colEnd   = cE[0].D();
    const double midRow = (rowBegin + rowEnd) * 0.5;
    const double midCol = (colBegin + colEnd) * 0.5;
    const double cc = -(a * midCol + b * midRow);

    out.a = a;
    out.b = b;
    out.c = cc;
    out.startPoint = { rowBegin, colBegin };
    out.endPoint   = { rowEnd,   colEnd };
    out.angleRad   = std::atan2(rowEnd - rowBegin, colEnd - colBegin);

    double errSum = 0.0;
    for (const auto& p : pts)
        errSum += std::fabs(a * p.col + b * p.row + cc);
    out.fitError = errSum / static_cast<double>(pts.size());
    return true;
}
} // namespace

std::string EdgePairMeasureTool::type() const {
    return constants::tool_type::EdgePairMeasure;
}

domain::ToolConfig EdgePairMeasureTool::toConfig() const {
    domain::ToolConfig config;
    config.toolId = id_; config.toolName = name_; config.toolType = type();
    config.enabled = enabled_; config.outputFeatureId = outputFeatureId_;
    config.referenceToolId = referenceToolId_;
    config.edgePairParams = params_;
    return config;
}

EdgePairMeasureTool::EdgePairMeasureTool(std::string id,
                                         std::string name,
                                         std::string outputFeatureId,
                                         domain::EdgePairToolParams params, bool enabled, std::string referenceToolId)
    : id_(std::move(id)),
      name_(std::move(name)),
      outputFeatureId_(std::move(outputFeatureId)),
      referenceToolId_(std::move(referenceToolId)),
      enabled_(enabled),
      params_(std::move(params)) {}

bool EdgePairMeasureTool::validate(int imgWidth, int imgHeight) {
    const auto& roi = params_.roi;
    if (!roi.isValid) {
        result_.message = "ROI 未设置";
        return false;
    }
    if (roi.length1 < 2.0 || roi.length2 < 1.0) {
        result_.message = "ROI 长宽过小";
        return false;
    }
    if (roi.centerCol < 0 || roi.centerCol > imgWidth ||
        roi.centerRow < 0 || roi.centerRow > imgHeight) {
        result_.message = "ROI 超出图像范围";
        return false;
    }
    if (params_.caliperCount < 2)      { result_.message = "卡尺数量必须 >= 2"; return false; }
    if (params_.caliperLength < 2.0)   { result_.message = "搜索长度过小"; return false; }
    if (params_.caliperWidth < 1.0)    { result_.message = "卡尺宽度过小"; return false; }
    if (params_.sigma <= 0.0)          { result_.message = "sigma 必须 > 0"; return false; }
    if (params_.threshold < 0.0)       { result_.message = "threshold 必须 >= 0"; return false; }
    if (params_.maxFitError <= 0.0)    { result_.message = "maxFitError 必须 > 0"; return false; }
    if (params_.minEdgePointCount < 2) { result_.message = "minEdgePointCount 必须 >= 2"; return false; }
    return true;
}

bool EdgePairMeasureTool::run(ToolContext& ctx) {
    struct RestoreParams { domain::EdgePairToolParams& target; domain::EdgePairToolParams value; ~RestoreParams() { target = value; } } restore{params_, params_};
    if (ctx.roiTransform.valid) params_.roi = domain::transformedRoi(params_.roi, ctx.roiTransform);
    runtimeRoi_ = params_.roi;
    result_ = domain::EdgePairToolResult{};
    lastError_.clear();

    if (!ctx.imageManager || !ctx.imageManager->hasImage()) {
        result_.message = "图像无效或未加载";
        lastError_ = result_.message;
        LOG_WARN("找一对边失败：" + result_.message);
        return false;
    }
    const auto& info = ctx.imageManager->info();
    if (!validate(info.width, info.height)) {
        lastError_ = result_.message;
        LOG_WARN("找一对边失败：" + result_.message);
        return false;
    }

    LOG_INFO("找一对边开始：" + name_ + "（卡尺数=" + std::to_string(params_.caliperCount) + "）");

    const auto& roi = params_.roi;
    const double phi = roi.phi;
    const double s = std::sin(phi);
    const double cphi = std::cos(phi);
    // 卡尺沿 ROI 主轴均布；卡尺扫描方向与主轴垂直，卡尺自身角度 = phi - pi/2
    const double caliperPhi = phi - kPi / 2.0;
    const int N = params_.caliperCount;

    std::vector<domain::Point2D>& pts1 = result_.edgePoints1;
    std::vector<domain::Point2D>& pts2 = result_.edgePoints2;

    try {
        const HObject& image = ctx.imageManager->image();

        for (int i = 0; i < N; ++i) {
            double t = (N == 1) ? 0.0
                     : (-roi.length1 + (2.0 * roi.length1) * i / (N - 1));
            double crow = roi.centerRow + t * (-s);
            double ccol = roi.centerCol + t * (cphi);

            HTuple measureHandle;
            GenMeasureRectangle2(crow, ccol, caliperPhi,
                                 params_.caliperLength / 2.0,
                                 params_.caliperWidth / 2.0,
                                 info.width, info.height,
                                 "nearest_neighbor", &measureHandle);

            // 提取成对边缘：每卡尺沿扫描方向找 first/second 边组成的边对
            HTuple rowF, colF, ampF, rowS, colS, ampS, intra, inter;
            MeasurePairs(image, measureHandle,
                         params_.sigma, params_.threshold,
                         params_.transition.c_str(), params_.select.c_str(),
                         &rowF, &colF, &ampF, &rowS, &colS, &ampS, &intra, &inter);

            CloseMeasure(measureHandle);

            if (rowF.Length() <= 0 || rowS.Length() <= 0) continue;

            // 取第一对（索引 0）：first → line1，second → line2
            domain::Point2D p1{ rowF[0].D(), colF[0].D() };
            domain::Point2D p2{ rowS[0].D(), colS[0].D() };
            pts1.push_back(p1);
            pts2.push_back(p2);
        }

        const int need = params_.minEdgePointCount;
        if (static_cast<int>(pts1.size()) < need || static_cast<int>(pts2.size()) < need) {
            result_.message = "边缘点数量不足：边1=" + std::to_string(pts1.size())
                            + "，边2=" + std::to_string(pts2.size())
                            + "（要求每条 >= " + std::to_string(need) + "）";
            lastError_ = result_.message;
            LOG_WARN("找一对边失败：" + result_.message);
            return false;
        }

        domain::Line2D& line1 = result_.result.line1;
        domain::Line2D& line2 = result_.result.line2;
        if (!fitLineFromPoints(pts1, line1) || !fitLineFromPoints(pts2, line2)) {
            result_.message = "直线拟合失败";
            lastError_ = result_.message;
            LOG_WARN("找一对边失败：" + result_.message);
            return false;
        }

        if (line1.fitError > params_.maxFitError || line2.fitError > params_.maxFitError) {
            result_.message = "拟合误差过大：边1=" + std::to_string(line1.fitError)
                            + "，边2=" + std::to_string(line2.fitError)
                            + " > " + std::to_string(params_.maxFitError);
            lastError_ = result_.message;
            LOG_WARN("找一对边失败：" + result_.message);
            return false; // 保留拟合线供显示参考，但判为失败
        }

        // 两线距离：line1 中点到 line2 的垂距（line2 已归一化 a^2+b^2=1）
        const double mid1Row = (line1.startPoint.row + line1.endPoint.row) * 0.5;
        const double mid1Col = (line1.startPoint.col + line1.endPoint.col) * 0.5;
        result_.result.distance =
            std::fabs(line2.a * mid1Col + line2.b * mid1Row + line2.c);

        // 中线：两条边对应端点的中点连线
        domain::Line2D& mid = result_.result.centerLine;
        mid.startPoint = { (line1.startPoint.row + line2.startPoint.row) * 0.5,
                           (line1.startPoint.col + line2.startPoint.col) * 0.5 };
        mid.endPoint   = { (line1.endPoint.row + line2.endPoint.row) * 0.5,
                           (line1.endPoint.col + line2.endPoint.col) * 0.5 };
        mid.angleRad   = std::atan2(mid.endPoint.row - mid.startPoint.row,
                                    mid.endPoint.col - mid.startPoint.col);

        result_.success = true;
        result_.message = "找一对边成功：边缘点=" + std::to_string(pts1.size())
                        + "对，距离=" + std::to_string(result_.result.distance) + " px";
        if (ctx.featureManager)
            ctx.featureManager->setEdgePair(outputFeatureId_, result_.result);

        LOG_INFO(result_.message);
        return true;

    } catch (HException& e) {
        result_.message = halcon::formatException(e);
        lastError_ = result_.message;
        LOG_ERROR("找一对边 HALCON 异常：" + result_.message);
        return false;
    }
}

} // namespace tools
