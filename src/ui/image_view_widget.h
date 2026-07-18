#pragma once
#include <QWidget>
#include <QAbstractNativeEventFilter>
#include <QPoint>
#include <string>
#include <vector>
#include "HalconCpp.h"
#include "domain/roi_data.h"
#include "domain/line_tool_types.h"
#include "domain/circle_tool_types.h"
#include "domain/edge_pair_tool_types.h"
#include "domain/template_match_tool_types.h"

// ============================================================================
// image_view_widget.h —— 图像显示区（设计文档 2.4 / 8.2）
// 采用“HALCON 窗口嵌入 Qt”方案：在本 QWidget 的原生窗口句柄上创建 HWindow，
// 负责显示图像、ROI（旋转矩形）、边缘点、拟合直线。
// 这是 UI 层唯一允许触碰 HALCON 的显示型控件，不承载测量算法。
// ============================================================================
namespace ui {

class ImageViewWidget : public QWidget, public QAbstractNativeEventFilter {
    Q_OBJECT
public:
    explicit ImageViewWidget(QWidget* parent = nullptr);
    ~ImageViewWidget() override;

    // 设置底图（HALCON 图像句柄 + 尺寸）
    void showImage(const HalconCpp::HObject& image, int width, int height);

    // 清空底图与叠加层
    void clearView();

    // 叠加层管理
    void clearOverlays();
    void addRoi(const domain::RoiData& roi);
    // 模板定位成功后的运行时 ROI（洋红色），与绿色示教 ROI 区分。
    void addTemplateMatchRoi(const domain::RoiData& roi);
    void addLineResult(const domain::LineToolResult& result);
    void addCircleRoi(const domain::CircleRoiData& roi);
    void addCircleResult(const domain::CircleToolResult& result);
    void addEdgePairResult(const domain::EdgePairToolResult& result);
    void addTemplateMatchResult(const domain::TemplateMatchResult& result);

    // 若 io.isValid 为真，则以其为初值允许用户拖拽修改；成功绘制后回写 io 并返回 true。
    bool drawRoi(domain::RoiData& io);

    // 交互式绘制圆 ROI（HALCON draw_circle / draw_circle_mod）。
    // 若 io.isValid 为真，则以其为初值允许修改；成功绘制后回写 io 并返回 true。
    bool drawCircleRoi(domain::CircleRoiData& io);

    // 显示缩放：适应窗口（完整显示图像） / 原始大小（1:1，居中）
    void fitWindow();
    void originalSize();

    // 扫描方向箭头（仅提示当前工具的卡尺扫描方向，与边缘极性无关）：
    // 线/一对边为线性扫描（垂直于 ROI 长轴），圆为径向扫描（沿半径向外），始终单向
    void setLinearScanArrow(const domain::RoiData& roi);
    void setRadialScanArrow(const domain::CircleRoiData& roi);
    void clearScanArrow();

    // 视图操作（按钮驱动）：以视图中心为基准放大/缩小、按当前视图比例平移
    void zoomIn();
    void zoomOut();
    void panLeft();
    void panRight();
    void panUp();
    void panDown();

    // 当前缩放百分比（屏幕像素/图像像素 × 100）
    double zoomPercent() const;

    // 重绘当前底图与全部叠加层
    void render();

signals:
    // 视图变化（缩放/平移/适应）后发出，携带当前缩放百分比，供 UI 显示
    void viewChanged(double zoomPercent);

protected:
    // 交给 HALCON 原生窗口绘制，禁止 Qt 在其上作画
    QPaintEngine* paintEngine() const override { return nullptr; }
    void resizeEvent(QResizeEvent* e) override;
    void showEvent(QShowEvent* e) override;
    // 拦截 WM_MOUSEWHEEL：光标在图像窗口上时以滚轮缩放（HALCON 子窗口会吞掉 Qt 事件）
    bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;

private:
    void ensureWindow();
    // 按“适应窗口”重新计算视图中心与显示高度（letterbox 等比）
    void computeFitView();
    // 缩放（factor<1 放大、>1 缩小），以视图中心为基准
    void zoomBy(double factor);
    // 以某个窗口像素点为锚缩放，使该点下的图像坐标保持不动（滚轮缩放专用）
    void zoomAtPixel(double factor, double pxCol, double pxRow);
    // 按当前视图比例平移（fracRow/fracCol 为相对当前显示区域的比例）
    void panBy(double fracRow, double fracCol);

    HalconCpp::HWindow* window_ = nullptr;
    HalconCpp::HObject  image_;
    bool                hasImage_ = false;
    int                 imgW_ = 0;
    int                 imgH_ = 0;
    bool                fitMode_ = true;   // true=适应窗口(随窗口变化重算)，false=自由缩放/平移

    // 自由视图状态（图像坐标系）：显示区域中心 + 显示区域高度（宽度由窗口宽高比推导，保证不变形）
    double              viewCenterRow_ = 0.0;
    double              viewCenterCol_ = 0.0;
    double              viewPartH_     = 0.0;

    std::vector<domain::RoiData>         rois_;
    std::vector<domain::RoiData>         templateMatchRois_;
    std::vector<domain::LineToolResult>  lineResults_;
    std::vector<domain::CircleRoiData>   circleRois_;
    std::vector<domain::CircleToolResult> circleResults_;
    std::vector<domain::EdgePairToolResult> edgePairResults_;
    std::vector<domain::TemplateMatchResult> templateMatchResults_;

    // 扫描方向箭头（不随 clearOverlays 清除，仅跟随当前工具变化）
    // 箭头在屏幕上保持固定视觉长度，长度在 render() 中按当前缩放换算
    struct ScanArrow {
        bool        valid   = false;
        double      row     = 0.0;   // 锚点：线性=ROI 中心；圆=圆上代表点
        double      col     = 0.0;
        double      dRow    = 0.0;   // 扫描方向单位向量（row 向下）
        double      dCol    = 0.0;
    };
    ScanArrow scanArrow_;

    // 右键拖拽平移（坐标为 Windows 物理屏幕像素）
    bool   panning_ = false;
    QPoint lastPanScreenPos_;

};

} // namespace ui
