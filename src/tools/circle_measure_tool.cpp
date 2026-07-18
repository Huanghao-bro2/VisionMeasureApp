#include "circle_measure_tool.h"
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

// 根据 select 规则从一个卡尺的多个边缘中挑选要使用的下标
std::vector<int> selectEdges(const std::string& select, const HTuple& amplitude) {
    const int cnt = static_cast<int>(amplitude.Length());
    std::vector<int> idx;
    if (cnt <= 0) return idx;

    if (select == constants::edge_select::All) {
        for (int i = 0; i < cnt; ++i) idx.push_back(i);
    } else if (select == constants::edge_select::First) {
        idx.push_back(0);
    } else if (select == constants::edge_select::Last) {
        idx.push_back(cnt - 1);
    } else { // strongest：幅值绝对值最大
        int best = 0;
        double bestAmp = std::fabs(amplitude[0].D());
        for (int i = 1; i < cnt; ++i) {
            double a = std::fabs(amplitude[i].D());
            if (a > bestAmp) { bestAmp = a; best = i; }
        }
        idx.push_back(best);
    }
    return idx;
}
} // namespace

std::string CircleMeasureTool::type() const {
    return constants::tool_type::CircleMeasure;
}

domain::ToolConfig CircleMeasureTool::toConfig() const {
    domain::ToolConfig config;
    config.toolId = id_; config.toolName = name_; config.toolType = type();
    config.enabled = enabled_; config.outputFeatureId = outputFeatureId_;
    config.referenceToolId = referenceToolId_;
    config.circleParams = params_;
    return config;
}

CircleMeasureTool::CircleMeasureTool(std::string id,
                                     std::string name,
                                     std::string outputFeatureId,
                                     domain::CircleToolParams params, bool enabled, std::string referenceToolId)
    : id_(std::move(id)),
      name_(std::move(name)),
      outputFeatureId_(std::move(outputFeatureId)),
      referenceToolId_(std::move(referenceToolId)),
      enabled_(enabled),
      params_(std::move(params)) {}

bool CircleMeasureTool::validate(int imgWidth, int imgHeight) {
    const auto& roi = params_.roi;
    if (!roi.isValid) {
        result_.message = "圆 ROI 未设置";
        return false;
    }
    if (roi.radius < 2.0) {
        result_.message = "圆半径过小";
        return false;
    }
    if (roi.centerCol < 0 || roi.centerCol > imgWidth ||
        roi.centerRow < 0 || roi.centerRow > imgHeight) {
        result_.message = "圆心超出图像范围";
        return false;
    }
    if (params_.caliperCount < 3)      { result_.message = "卡尺数量必须 >= 3"; return false; }
    if (params_.caliperLength < 2.0)   { result_.message = "搜索长度过小"; return false; }
    if (params_.caliperWidth < 1.0)    { result_.message = "卡尺宽度过小"; return false; }
    if (params_.sigma <= 0.0)          { result_.message = "sigma 必须 > 0"; return false; }
    if (params_.threshold < 0.0)       { result_.message = "threshold 必须 >= 0"; return false; }
    if (params_.maxFitError <= 0.0)    { result_.message = "maxFitError 必须 > 0"; return false; }
    if (params_.minEdgePointCount < 3) { result_.message = "minEdgePointCount 必须 >= 3"; return false; }
    return true;
}

bool CircleMeasureTool::run(ToolContext& ctx) {
    struct RestoreParams { domain::CircleToolParams& target; domain::CircleToolParams value; ~RestoreParams() { target = value; } } restore{params_, params_};
    if (ctx.roiTransform.valid) params_.roi = domain::transformedRoi(params_.roi, ctx.roiTransform);
    runtimeRoi_ = params_.roi;
    result_ = domain::CircleToolResult{};
    lastError_.clear();

    if (!ctx.imageManager || !ctx.imageManager->hasImage()) {
        result_.message = "图像无效或未加载";
        lastError_ = result_.message;
        LOG_WARN("找圆失败：" + result_.message);
        return false;
    }
    const auto& info = ctx.imageManager->info();
    if (!validate(info.width, info.height)) {
        lastError_ = result_.message;
        LOG_WARN("找圆失败：" + result_.message);
        return false;
    }

    LOG_INFO("找圆开始：" + name_ + "（卡尺数=" + std::to_string(params_.caliperCount) + "）");

    const auto& roi = params_.roi;
    const int N = params_.caliperCount;
    std::vector<domain::Point2D>& pts = result_.edgePoints;

    try {
        const HObject& image = ctx.imageManager->image();

        for (int i = 0; i < N; ++i) {
            const double theta = 2.0 * kPi * i / N;
            // 标称圆上的采样点（row 向下，col 向右）
            const double crow = roi.centerRow + roi.radius * std::sin(theta);
            const double ccol = roi.centerCol + roi.radius * std::cos(theta);
            // 卡尺主轴（length1）指向径向：rectangle2 orientation = -theta
            const double caliperPhi = -theta;

            HTuple measureHandle;
            GenMeasureRectangle2(crow, ccol, caliperPhi,
                                 params_.caliperLength / 2.0,
                                 params_.caliperWidth / 2.0,
                                 info.width, info.height,
                                 "nearest_neighbor", &measureHandle);

            HTuple rowE, colE, amp, dist;
            MeasurePos(image, measureHandle,
                       params_.sigma, params_.threshold,
                       params_.transition.c_str(), "all",
                       &rowE, &colE, &amp, &dist);

            CloseMeasure(measureHandle);

            if (rowE.Length() <= 0) continue;

            for (int k : selectEdges(params_.select, amp)) {
                domain::Point2D p;
                p.row = rowE[k].D();
                p.col = colE[k].D();
                pts.push_back(p);
            }
        }

        if (static_cast<int>(pts.size()) < params_.minEdgePointCount) {
            result_.message = "边缘点数量不足：" + std::to_string(pts.size())
                            + " < " + std::to_string(params_.minEdgePointCount);
            lastError_ = result_.message;
            LOG_WARN("找圆失败：" + result_.message);
            return false;
        }

        // 由边缘点生成 XLD 轮廓并拟合圆
        HTuple rowsT, colsT;
        for (const auto& p : pts) { rowsT.Append(p.row); colsT.Append(p.col); }
        HObject contour;
        GenContourPolygonXld(&contour, rowsT, colsT);

        HTuple cRow, cCol, cRad, startPhi, endPhi, pointOrder;
        FitCircleContourXld(contour, "algebraic", -1, 0, 0, 3, 2.0,
                            &cRow, &cCol, &cRad, &startPhi, &endPhi, &pointOrder);

        if (cRad.Length() <= 0 || cRad[0].D() <= 0.0) {
            result_.message = "圆拟合失败";
            lastError_ = result_.message;
            LOG_WARN("找圆失败：" + result_.message);
            return false;
        }

        domain::Circle2D& circle = result_.fittedCircle;
        circle.center.row = cRow[0].D();
        circle.center.col = cCol[0].D();
        circle.radius     = cRad[0].D();

        // 拟合误差：各边缘点到拟合圆的平均径向偏差（px）
        double errSum = 0.0;
        for (const auto& p : pts) {
            const double dr = p.row - circle.center.row;
            const double dc = p.col - circle.center.col;
            errSum += std::fabs(std::sqrt(dr * dr + dc * dc) - circle.radius);
        }
        circle.fitError = errSum / static_cast<double>(pts.size());

        if (circle.fitError > params_.maxFitError) {
            result_.message = "拟合误差过大：" + std::to_string(circle.fitError)
                            + " > " + std::to_string(params_.maxFitError);
            lastError_ = result_.message;
            LOG_WARN("找圆失败：" + result_.message);
            return false; // 保留 fittedCircle 供显示参考，但判为失败
        }

        result_.success = true;
        result_.message = "找圆成功：边缘点=" + std::to_string(pts.size())
                        + "，半径=" + std::to_string(circle.radius)
                        + " px，拟合误差=" + std::to_string(circle.fitError) + " px";
        if (ctx.featureManager)
            ctx.featureManager->setCircle(outputFeatureId_, circle);

        LOG_INFO(result_.message);
        return true;

    } catch (HException& e) {
        result_.message = halcon::formatException(e);
        lastError_ = result_.message;
        LOG_ERROR("找圆 HALCON 异常：" + result_.message);
        return false;
    }
}

} // namespace tools
