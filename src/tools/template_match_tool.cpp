#include "template_match_tool.h"

#include <QDir>
#include <QFileInfo>

#include "HalconCpp.h"
#include "common/constants.h"
#include "manager/image_manager.h"
#include "tool_context.h"

using namespace HalconCpp;

namespace tools {
namespace {

constexpr const char* kModelRelativeDir = "models";
constexpr const char* kModelExtension = ".shm";

// 保证异常路径上也释放 HALCON 模型句柄。
class ShapeModelGuard {
public:
    explicit ShapeModelGuard(HTuple& handle) : handle_(handle) {}
    ~ShapeModelGuard() {
        if (handle_.Length() > 0) {
            try {
                ClearShapeModel(handle_);
            } catch (...) {
            }
        }
    }

    ShapeModelGuard(const ShapeModelGuard&) = delete;
    ShapeModelGuard& operator=(const ShapeModelGuard&) = delete;

private:
    HTuple& handle_;
};

QString absoluteModelPath(const ToolContext& context,
                          const std::string& relativeModelFile) {
    return QDir(QString::fromStdString(context.projectDir))
        .filePath(QString::fromStdString(relativeModelFile));
}

} // namespace

TemplateMatchTool::TemplateMatchTool(std::string id,
                                     std::string name,
                                     std::string featureId,
                                     domain::TemplateMatchToolParams params,
                                     bool enabled,
                                     std::string referenceToolId)
    : id_(std::move(id)),
      name_(std::move(name)),
      featureId_(std::move(featureId)),
      referenceToolId_(std::move(referenceToolId)),
      enabled_(enabled),
      params_(std::move(params)) {}

std::string TemplateMatchTool::type() const {
    return constants::tool_type::TemplateMatch;
}

domain::ToolConfig TemplateMatchTool::toConfig() const {
    domain::ToolConfig config;
    config.toolId = id_;
    config.toolName = name_;
    config.toolType = type();
    config.enabled = enabled_;
    config.outputFeatureId = featureId_;
    config.referenceToolId = referenceToolId_;
    config.templateMatchParams = params_;
    return config;
}

bool TemplateMatchTool::teach(ToolContext& context, const std::string& modelPath) {
    lastError_.clear();
    result_ = {};

    if (!context.imageManager || !context.imageManager->hasImage()) {
        lastError_ = "请先加载图像";
        return false;
    }
    if (!params_.roi.isValid) {
        lastError_ = "请先绘制模板 ROI";
        return false;
    }

    try {
        HObject templateRegion;
        HObject reducedImage;
        GenRectangle2(&templateRegion,
                      params_.roi.centerRow, params_.roi.centerCol, params_.roi.phi,
                      params_.roi.length1, params_.roi.length2);
        ReduceDomain(context.imageManager->image(), templateRegion, &reducedImage);

        HTuple modelHandle;
        ShapeModelGuard modelGuard(modelHandle);
        const HTuple numLevels = params_.numLevels > 0
            ? HTuple(params_.numLevels) : HTuple("auto");
        const HTuple minContrast = params_.minContrast > 0
            ? HTuple(params_.minContrast) : HTuple("auto");
        CreateShapeModel(reducedImage,
                         numLevels,
                         params_.angleStart,
                         params_.angleExtent,
                         "auto",
                         "auto",
                         params_.metric.c_str(),
                         "auto",
                         minContrast,
                         &modelHandle);

        // Shape model 原点坐标相对示教区域重心；(0, 0) 即示教 ROI 中心。
        SetShapeModelOrigin(modelHandle, 0.0, 0.0);

        const QFileInfo outputInfo(QString::fromStdString(modelPath));
        if (!QDir().mkpath(outputInfo.absolutePath())) {
            lastError_ = "无法创建模板模型目录";
            return false;
        }
        WriteShapeModel(modelHandle, modelPath.c_str());

        params_.modelFile = QString("%1/%2%3")
                                .arg(kModelRelativeDir,
                                     QString::fromStdString(id_),
                                     kModelExtension)
                                .toStdString();
        result_.message = "模板示教成功";
        return true;
    } catch (const HException& exception) {
        lastError_ = exception.ErrorMessage().Text();
        result_.message = lastError_;
        return false;
    }
}

bool TemplateMatchTool::run(ToolContext& context) {
    result_ = {};
    lastError_.clear();

    if (!context.imageManager || !context.imageManager->hasImage()) {
        lastError_ = "未加载图像";
        result_.message = lastError_;
        return false;
    }
    if (params_.modelFile.empty()) {
        lastError_ = "模板模型不存在，请先绘制 ROI 进行示教";
        result_.message = lastError_;
        return false;
    }

    const QString modelPath = absoluteModelPath(context, params_.modelFile);
    if (!QFileInfo::exists(modelPath)) {
        lastError_ = "模板模型文件不存在，请重新示教";
        result_.message = lastError_;
        return false;
    }

    try {
        HTuple modelHandle;
        ShapeModelGuard modelGuard(modelHandle);
        ReadShapeModel(modelPath.toStdString().c_str(), &modelHandle);

        HTuple rows;
        HTuple cols;
        HTuple angles;
        HTuple scores;
        FindShapeModel(context.imageManager->image(),
                       modelHandle,
                       params_.angleStart,
                       params_.angleExtent,
                       params_.minScore,
                       1,
                       0.5,
                       params_.subPixel.c_str(),
                       params_.numLevels,
                       params_.greediness,
                       &rows,
                       &cols,
                       &angles,
                       &scores);

        if (scores.Length() < 1) {
            lastError_ = "未找到满足分数要求的模板";
            result_.message = lastError_;
            return false;
        }

        result_.success = true;
        result_.row = rows[0].D();
        result_.col = cols[0].D();
        result_.angle = angles[0].D();
        result_.score = scores[0].D();
        result_.message = "定位成功";
        return true;
    } catch (const HException& exception) {
        lastError_ = exception.ErrorMessage().Text();
        result_.message = lastError_;
        return false;
    }
}

} // namespace tools
