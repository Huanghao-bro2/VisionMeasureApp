#include "line_measure_tool.h"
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
std::vector<int> selectEdges(const std::string& select,
                             const HTuple& amplitude) {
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

std::string LineMeasureTool::type() const {
    return constants::tool_type::LineMeasure;
}

domain::ToolConfig LineMeasureTool::toConfig() const {
    domain::ToolConfig config;
    config.toolId = id_; config.toolName = name_; config.toolType = type();
    config.enabled = enabled_; config.outputFeatureId = outputFeatureId_;
    config.referenceToolId = referenceToolId_;
    config.params = params_; config.roi = params_.roi;
    return config;
}

LineMeasureTool::LineMeasureTool(std::string id,
                                 std::string name,
                                 std::string outputFeatureId,
                                 domain::LineToolParams params, bool enabled, std::string referenceToolId)
    : id_(std::move(id)),
      name_(std::move(name)),
      outputFeatureId_(std::move(outputFeatureId)),
      referenceToolId_(std::move(referenceToolId)),
      enabled_(enabled),
      params_(std::move(params)) {}

bool LineMeasureTool::validate(int imgWidth, int imgHeight) {
    const auto& roi = params_.roi;
    // ROI 校验（设计文档 18.3）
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
    // 参数校验（设计文档 18.4）
    if (params_.caliperCount < 1) { result_.message = "卡尺数量必须 >= 1"; return false; }
    if (params_.sigma <= 0.0)     { result_.message = "sigma 必须 > 0"; return false; }
    if (params_.threshold < 0.0)  { result_.message = "threshold 必须 >= 0"; return false; }
    if (params_.maxFitError <= 0.0) { result_.message = "maxFitError 必须 > 0"; return false; }
    if (params_.minEdgePointCount < 2) { result_.message = "minEdgePointCount 必须 >= 2"; return false; }
    return true;
}

bool LineMeasureTool::run(ToolContext& ctx) {
    struct RestoreParams { domain::LineToolParams& target; domain::LineToolParams value; ~RestoreParams() { target = value; } } restore{params_, params_};
    if (ctx.roiTransform.valid) params_.roi = domain::transformedRoi(params_.roi, ctx.roiTransform);
    runtimeRoi_ = params_.roi;
    // 复位结果
    result_ = domain::LineToolResult{};
    lastError_.clear();

    // 图像校验（设计文档 18.1）
    if (!ctx.imageManager || !ctx.imageManager->hasImage()) {
        result_.message = "图像无效或未加载";
        lastError_ = result_.message;
        LOG_WARN("找线失败：" + result_.message);
        return false;
    }
    const auto& info = ctx.imageManager->info();
    if (!validate(info.width, info.height)) {
        lastError_ = result_.message;
        LOG_WARN("找线失败：" + result_.message);
        return false;
    }

    LOG_INFO("找线开始：" + name_ + "（卡尺数=" + std::to_string(params_.caliperCount) + "）");

    const auto& roi = params_.roi;
    const double phi = roi.phi;
    const double s = std::sin(phi);
    const double cphi = std::cos(phi);
    // ROI 主轴（边缘方向）单位向量 u=(-sin, cos)（row,col）
    // 卡尺扫描方向与主轴垂直，卡尺自身的角度 = phi - pi/2
    const double caliperPhi = phi - kPi / 2.0;
    const int N = params_.caliperCount;

    std::vector<domain::Point2D>& pts = result_.edgePoints;

    try {
        const HObject& image = ctx.imageManager->image();

        for (int i = 0; i < N; ++i) {
            // 卡尺沿主轴分布于 [-length1, +length1]
            double t = (N == 1) ? 0.0
                     : (-roi.length1 + (2.0 * roi.length1) * i / (N - 1));
            double crow = roi.centerRow + t * (-s);
            double ccol = roi.centerCol + t * (cphi);

            // 生成测量矩形：主轴=扫描方向，半长=搜索长度/2，半宽=卡尺宽度/2
            HTuple measureHandle;
            GenMeasureRectangle2(crow, ccol, caliperPhi,
                                 params_.caliperLength / 2.0,
                                 params_.caliperWidth / 2.0,
                                 info.width, info.height,
                                 "nearest_neighbor", &measureHandle);

            // 提取边缘（Select 传 "all"，由 C++ 侧按 select 规则挑选，支持 strongest）
            HTuple rowE, colE, amp, dist;
            MeasurePos(image, measureHandle,
                       params_.sigma, params_.threshold,
                       params_.transition.c_str(), "all",
                       &rowE, &colE, &amp, &dist);

            CloseMeasure(measureHandle); // 释放卡尺句柄，避免泄漏

            if (rowE.Length() <= 0) continue;

            for (int k : selectEdges(params_.select, amp)) {
                domain::Point2D p;
                p.row = rowE[k].D();
                p.col = colE[k].D();
                pts.push_back(p);
            }
        }

        // 边缘点数量校验
        if (static_cast<int>(pts.size()) < params_.minEdgePointCount) {
            result_.message = "边缘点数量不足：" + std::to_string(pts.size())
                            + " < " + std::to_string(params_.minEdgePointCount);
            lastError_ = result_.message;
            LOG_WARN("找线失败：" + result_.message);
            return false;
        }

        // 由边缘点生成 XLD 轮廓并拟合直线
        HTuple rowsT, colsT;
        for (const auto& p : pts) {
            rowsT.Append(p.row);
            colsT.Append(p.col);
        }
        HObject contour;
        GenContourPolygonXld(&contour, rowsT, colsT);

        HTuple rB, cB, rE, cE, nr, nc, distFit;
        FitLineContourXld(contour, "tukey", -1, 0, 5, 2.0,
                          &rB, &cB, &rE, &cE, &nr, &nc, &distFit);

        // 构造 Line2D：法向量 (nr,nc) → 一般式 a*col + b*row + c = 0
        double a = nc[0].D();  // col 系数
        double b = nr[0].D();  // row 系数
        double norm = std::sqrt(a * a + b * b);
        if (norm > 1e-12) { a /= norm; b /= norm; }

        const double rowBegin = rB[0].D(), colBegin = cB[0].D();
        const double rowEnd   = rE[0].D(), colEnd   = cE[0].D();
        // 用直线中点确定常数项 c，保证符号一致：a*col + b*row + c = 0
        const double midRow = (rowBegin + rowEnd) * 0.5;
        const double midCol = (colBegin + colEnd) * 0.5;
        const double cc = -(a * midCol + b * midRow);

        domain::Line2D& line = result_.fittedLine;
        line.a = a;
        line.b = b;
        line.c = cc;
        line.startPoint = { rowBegin, colBegin };
        line.endPoint   = { rowEnd,   colEnd };
        line.angleRad   = std::atan2(rowEnd - rowBegin, colEnd - colBegin);

        // 拟合误差：各边缘点到拟合直线的平均距离（px）
        double errSum = 0.0;
        for (const auto& p : pts)
            errSum += std::fabs(a * p.col + b * p.row + cc);
        line.fitError = errSum / static_cast<double>(pts.size());

        // 拟合误差判定（设计文档 12.6/12.7）
        if (line.fitError > params_.maxFitError) {
            result_.message = "拟合误差过大：" + std::to_string(line.fitError)
                            + " > " + std::to_string(params_.maxFitError);
            lastError_ = result_.message;
            LOG_WARN("找线失败：" + result_.message);
            return false; // 保留 fittedLine 供显示参考，但判为失败
        }

        // 成功：输出结果并回填几何特征（FIX-2）
        result_.success = true;
        result_.message = "找线成功：边缘点=" + std::to_string(pts.size())
                        + "，拟合误差=" + std::to_string(line.fitError) + " px";
        if (ctx.featureManager)
            ctx.featureManager->setLine(outputFeatureId_, line);

        LOG_INFO(result_.message);
        return true;

    } catch (HException& e) {
        // HALCON 异常不得穿透到 Qt 事件循环（设计文档 18.5）
        result_.message = halcon::formatException(e);
        lastError_ = result_.message;
        LOG_ERROR("找线 HALCON 异常：" + result_.message);
        return false;
    }
}

} // namespace tools
