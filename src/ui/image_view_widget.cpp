#include "image_view_widget.h"
#include <QResizeEvent>
#include <QShowEvent>
#include <QCoreApplication>
#include <QSize>
#include <algorithm>
#include <cmath>
#include "common/app_logger.h"
#include "halcon/halcon_exception_util.h"

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <windowsx.h>
#endif

using namespace HalconCpp;

namespace ui {

namespace {
QSize nativeClientSize(QWidget* widget) {
#ifdef _WIN32
    HWND hwnd = reinterpret_cast<HWND>(widget->winId());
    RECT rc{};
    if (hwnd && ::GetClientRect(hwnd, &rc)) {
        return QSize(std::max<LONG>(1, rc.right - rc.left),
                     std::max<LONG>(1, rc.bottom - rc.top));
    }
#endif
    const double dpr = widget->devicePixelRatioF();
    return QSize(std::max(1, static_cast<int>(std::lround(widget->width() * dpr))),
                 std::max(1, static_cast<int>(std::lround(widget->height() * dpr))));
}
} // namespace

ImageViewWidget::ImageViewWidget(QWidget* parent) : QWidget(parent) {
    // 让本控件拥有独立原生窗口句柄，并阻止 Qt 在其上绘制（交给 HALCON）
    setAttribute(Qt::WA_PaintOnScreen, true);
    setAttribute(Qt::WA_NativeWindow, true);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setMinimumSize(320, 160);
    setStyleSheet("background-color:#202020;");
    // 安装应用级原生事件过滤器，用于捕获落在 HALCON 子窗口上的鼠标滚轮
    if (auto* app = QCoreApplication::instance()) app->installNativeEventFilter(this);
}

ImageViewWidget::~ImageViewWidget() {
    if (auto* app = QCoreApplication::instance()) app->removeNativeEventFilter(this);
    if (window_) {
        try { delete window_; } catch (...) {}
        window_ = nullptr;
    }
}

void ImageViewWidget::ensureWindow() {
    if (window_) return;
    try {
        // 以本控件的原生窗口句柄作为 HALCON 窗口的父窗口（HWND -> void*）
        void* father = reinterpret_cast<void*>(winId());
        const QSize nativeSize = nativeClientSize(this);
        window_ = new HWindow(0, 0, nativeSize.width(), nativeSize.height(),
                              father, "visible", "");
        window_->SetColor("green");
        window_->SetLineWidth(2);
        window_->SetDraw("margin");   // 矩形/圆等只画边框，不填充
    } catch (HException& e) {
        LOG_ERROR("创建 HALCON 显示窗口失败：" + halcon::formatException(e));
        window_ = nullptr;
    }
}

void ImageViewWidget::showImage(const HalconCpp::HObject& image, int width, int height) {
    image_    = image;
    imgW_     = width;
    imgH_     = height;
    hasImage_ = (width > 0 && height > 0);
    fitMode_  = true;          // 新图像默认适应窗口
    viewPartH_ = 0.0;          // 迫使下次渲染重算视图
    ensureWindow();
    render();
}

void ImageViewWidget::clearView() {
    hasImage_ = false;
    imgW_ = imgH_ = 0;
    rois_.clear();
    templateMatchRois_.clear();
    lineResults_.clear();
    circleRois_.clear();
    circleResults_.clear();
    edgePairResults_.clear();
    templateMatchResults_.clear();
    scanArrow_.valid = false;
    if (window_) {
        try { window_->ClearWindow(); } catch (HException&) {}
    }
}

void ImageViewWidget::clearOverlays() {
    rois_.clear();
    templateMatchRois_.clear();
    lineResults_.clear();
    circleRois_.clear();
    circleResults_.clear();
    edgePairResults_.clear();
    templateMatchResults_.clear();
}

void ImageViewWidget::setLinearScanArrow(const domain::RoiData& roi) {
    if (!roi.isValid) { clearScanArrow(); return; }
    // 线/一对边：扫描方向垂直于 ROI 主轴，方向单位向量 (row,col)=(cos φ, sin φ)
    scanArrow_.valid = true;
    scanArrow_.row   = roi.centerRow;
    scanArrow_.col   = roi.centerCol;
    scanArrow_.dRow  = std::cos(roi.phi);
    scanArrow_.dCol  = std::sin(roi.phi);
}

void ImageViewWidget::setRadialScanArrow(const domain::CircleRoiData& roi) {
    if (!roi.isValid) { clearScanArrow(); return; }
    // 圆：径向扫描，取圆右侧代表点，方向为径向向外 (row,col)=(0,1)
    scanArrow_.valid = true;
    scanArrow_.row   = roi.centerRow;
    scanArrow_.col   = roi.centerCol + roi.radius;
    scanArrow_.dRow  = 0.0;
    scanArrow_.dCol  = 1.0;
}

void ImageViewWidget::clearScanArrow() {
    scanArrow_.valid = false;
}

void ImageViewWidget::addRoi(const domain::RoiData& roi) {
    rois_.push_back(roi);
}

void ImageViewWidget::addTemplateMatchRoi(const domain::RoiData& roi) {
    templateMatchRois_.push_back(roi);
}

void ImageViewWidget::addLineResult(const domain::LineToolResult& result) {
    lineResults_.push_back(result);
}

void ImageViewWidget::addCircleRoi(const domain::CircleRoiData& roi) {
    circleRois_.push_back(roi);
}

void ImageViewWidget::addCircleResult(const domain::CircleToolResult& result) {
    circleResults_.push_back(result);
}

void ImageViewWidget::addEdgePairResult(const domain::EdgePairToolResult& result) {
    edgePairResults_.push_back(result);
}

void ImageViewWidget::addTemplateMatchResult(const domain::TemplateMatchResult& result) {
    templateMatchResults_.push_back(result);
}

void ImageViewWidget::render() {
    if (!window_) return;
    try {
        window_->ClearWindow();

        if (hasImage_) {
            // 适应窗口模式下随窗口尺寸实时重算，保证始终等比铺满且不变形
            if (fitMode_ || viewPartH_ <= 0.0) computeFitView();

            const double winW = std::max(1, width());
            const double winH = std::max(1, height());
            const double winAspect = winW / winH;
            const double partH = viewPartH_;
            const double partW = partH * winAspect;   // 宽度由窗口宽高比推导 → 不变形
            window_->SetPart(static_cast<Hlong>(std::lround(viewCenterRow_ - partH / 2.0)),
                             static_cast<Hlong>(std::lround(viewCenterCol_ - partW / 2.0)),
                             static_cast<Hlong>(std::lround(viewCenterRow_ + partH / 2.0)),
                             static_cast<Hlong>(std::lround(viewCenterCol_ + partW / 2.0)));
            window_->DispObj(image_);
        }

        // ROI：绿色旋转矩形
        window_->SetColor("green");
        window_->SetLineWidth(2);
        for (const auto& roi : rois_) {
            if (!roi.isValid) continue;
            window_->DispRectangle2(roi.centerRow, roi.centerCol, roi.phi, roi.length1, roi.length2);
        }

        // 模板匹配后的运行时 ROI：洋红色，与绿色示教 ROI 明确区分。
        window_->SetColor("magenta");
        window_->SetLineWidth(2);
        for (const auto& roi : templateMatchRois_) {
            if (!roi.isValid) continue;
            window_->DispRectangle2(roi.centerRow, roi.centerCol, roi.phi,
                                    roi.length1, roi.length2);
        }

        // 找线结果：红色边缘点 + 蓝色拟合直线
        for (const auto& r : lineResults_) {
            if (!r.edgePoints.empty()) {
                HTuple rows, cols;
                for (const auto& p : r.edgePoints) { rows.Append(p.row); cols.Append(p.col); }
                window_->SetColor("red");
                window_->DispCross(rows, cols, 12, 0);
            }
            if (r.success) {
                window_->SetColor("blue");
                window_->SetLineWidth(2);
                window_->DispLine(r.fittedLine.startPoint.row, r.fittedLine.startPoint.col,
                                  r.fittedLine.endPoint.row,   r.fittedLine.endPoint.col);
            }
        }

        // 圆 ROI：绿色标称圆
        window_->SetColor("green");
        window_->SetLineWidth(2);
        for (const auto& c : circleRois_) {
            if (!c.isValid) continue;
            window_->DispCircle(c.centerRow, c.centerCol, c.radius);
        }


        // 找圆结果：红色边缘点 + 蓝色拟合圆 + 红色圆心十字
        for (const auto& r : circleResults_) {
            if (!r.edgePoints.empty()) {
                HTuple rows, cols;
                for (const auto& p : r.edgePoints) { rows.Append(p.row); cols.Append(p.col); }
                window_->SetColor("red");
                window_->DispCross(rows, cols, 12, 0);
            }
            if (r.success) {
                window_->SetColor("blue");
                window_->SetLineWidth(2);
                window_->DispCircle(r.fittedCircle.center.row, r.fittedCircle.center.col,
                                    r.fittedCircle.radius);
                window_->SetColor("red");
                window_->DispCross(r.fittedCircle.center.row, r.fittedCircle.center.col, 16, 0);
            }
        }

        // 找一对边结果：红色边缘点 + 蓝色两条拟合边 + 绿色中线
        for (const auto& r : edgePairResults_) {
            if (!r.edgePoints1.empty() || !r.edgePoints2.empty()) {
                HTuple rows, cols;
                for (const auto& p : r.edgePoints1) { rows.Append(p.row); cols.Append(p.col); }
                for (const auto& p : r.edgePoints2) { rows.Append(p.row); cols.Append(p.col); }
                window_->SetColor("red");
                window_->DispCross(rows, cols, 12, 0);
            }
            if (r.success) {
                window_->SetColor("blue");
                window_->SetLineWidth(2);
                window_->DispLine(r.result.line1.startPoint.row, r.result.line1.startPoint.col,
                                  r.result.line1.endPoint.row,   r.result.line1.endPoint.col);
                window_->DispLine(r.result.line2.startPoint.row, r.result.line2.startPoint.col,
                                  r.result.line2.endPoint.row,   r.result.line2.endPoint.col);
                window_->SetColor("green");
                window_->DispLine(r.result.centerLine.startPoint.row, r.result.centerLine.startPoint.col,
                                  r.result.centerLine.endPoint.row,   r.result.centerLine.endPoint.col);
            }
        }

        // 模板定位结果：洋红色十字标记定位中心
        for (const auto& r : templateMatchResults_) {
            if (!r.success) continue;
            window_->SetColor("magenta");
            window_->SetLineWidth(2);
            window_->DispCross(r.row, r.col, 22, r.angle);
        }

        // 扫描方向提示箭头（黄色，单向）：仅表示卡尺扫描方向，与边缘极性无关
        // 长度固定为约屏幕像素，随缩放换算成图像像素，避免随 ROI 尺寸放大
        if (scanArrow_.valid && viewPartH_ > 0.0) {
            const double scale = std::max(1, height()) / viewPartH_;  // 屏幕像素/图像像素
            const double L    = 10.0 / scale;
            const double head = 4.0 / scale;
            const double r1 = scanArrow_.row, c1 = scanArrow_.col;
            const double vr = scanArrow_.dRow, vc = scanArrow_.dCol;
            window_->SetColor("yellow");
            window_->SetLineWidth(2);
            window_->DispArrow(r1, c1, r1 + vr * L, c1 + vc * L, head);
        }
    } catch (HException& e) {
        LOG_ERROR("显示刷新失败：" + halcon::formatException(e));
    }
    if (hasImage_) emit viewChanged(zoomPercent());
}

bool ImageViewWidget::drawRoi(domain::RoiData& io) {
    ensureWindow();
    if (!window_) return false;
    // 交互绘制前先把底图与现有 ROI 显示出来，作为拖拽参考
    render();
    try {
        double row = 0, col = 0, phi = 0, len1 = 0, len2 = 0;
        if (io.isValid) {
            // 以现有 ROI 为初值，允许用户拖拽/旋转修改（draw_rectangle2_mod）
            window_->DrawRectangle2Mod(io.centerRow, io.centerCol, io.phi,
                                       io.length1, io.length2,
                                       &row, &col, &phi, &len1, &len2);
        } else {
            // 从零开始交互绘制（draw_rectangle2）
            window_->DrawRectangle2(&row, &col, &phi, &len1, &len2);
        }
        io.centerRow = row;
        io.centerCol = col;
        io.phi       = phi;
        io.length1   = len1;
        io.length2   = len2;
        io.isValid   = true;
        return true;
    } catch (HException& e) {
        // 交互出错不应影响主流程
        LOG_ERROR("绘制 ROI 失败：" + halcon::formatException(e));
        return false;
    }
}

bool ImageViewWidget::drawCircleRoi(domain::CircleRoiData& io) {
    ensureWindow();
    if (!window_) return false;
    // 交互绘制前先把底图与现有叠加层显示出来，作为拖拽参考
    render();
    try {
        double row = 0, col = 0, radius = 0;
        if (io.isValid) {
            // 以现有圆为初值，允许用户拖拽/缩放修改（draw_circle_mod）
            window_->DrawCircleMod(io.centerRow, io.centerCol, io.radius,
                                   &row, &col, &radius);
        } else {
            // 从零开始交互绘制（draw_circle）
            window_->DrawCircle(&row, &col, &radius);
        }
        io.centerRow = row;
        io.centerCol = col;
        io.radius    = radius;
        io.isValid   = true;
        return true;
    } catch (HException& e) {
        LOG_ERROR("绘制圆 ROI 失败：" + halcon::formatException(e));
        return false;
    }
}

void ImageViewWidget::computeFitView() {
    if (imgW_ <= 0 || imgH_ <= 0) return;
    const double winW = std::max(1, width());
    const double winH = std::max(1, height());
    const double imgAspect = static_cast<double>(imgW_) / imgH_;
    const double winAspect = winW / winH;
    // 让整幅图像等比完整显示：窗口更宽则按图像高度贴合，否则按图像宽度贴合
    viewPartH_     = (winAspect > imgAspect) ? imgH_ : (imgW_ / winAspect);
    viewCenterRow_ = imgH_ / 2.0;
    viewCenterCol_ = imgW_ / 2.0;
}

double ImageViewWidget::zoomPercent() const {
    if (viewPartH_ <= 0.0) return 100.0;
    return std::max(1, height()) / viewPartH_ * 100.0;
}

void ImageViewWidget::zoomBy(double factor) {
    if (!hasImage_) return;
    if (fitMode_ || viewPartH_ <= 0.0) computeFitView();
    fitMode_ = false;
    // 限制缩放范围：最放大到显示高度约 8 像素，最缩小到图像高度的 8 倍
    const double minH = 8.0;
    const double maxH = std::max<double>(imgH_, imgW_) * 8.0;
    viewPartH_ = std::clamp(viewPartH_ * factor, minH, maxH);
    render();
}

void ImageViewWidget::zoomAtPixel(double factor, double pxCol, double pxRow) {
    if (!hasImage_) return;
    if (fitMode_ || viewPartH_ <= 0.0) computeFitView();
    fitMode_ = false;
    const double W = std::max(1, width());
    const double H = std::max(1, height());
    const double winAspect = W / H;
    const double partH = viewPartH_;
    const double partW = partH * winAspect;
    // 缩放前光标下的图像坐标
    const double imgRow = (viewCenterRow_ - partH / 2.0) + (pxRow / H) * partH;
    const double imgCol = (viewCenterCol_ - partW / 2.0) + (pxCol / W) * partW;
    // 应用缩放并夹紧
    const double minH = 8.0;
    const double maxH = std::max<double>(imgH_, imgW_) * 8.0;
    const double newPartH = std::clamp(partH * factor, minH, maxH);
    const double newPartW = newPartH * winAspect;
    // 保持光标下图像点在窗口中的相对位置不变
    viewCenterRow_ = imgRow - (pxRow / H) * newPartH + newPartH / 2.0;
    viewCenterCol_ = imgCol - (pxCol / W) * newPartW + newPartW / 2.0;
    viewPartH_ = newPartH;
    render();
}

void ImageViewWidget::panBy(double fracRow, double fracCol) {
    if (!hasImage_) return;
    if (fitMode_ || viewPartH_ <= 0.0) computeFitView();
    fitMode_ = false;
    const double winAspect = std::max(1, width()) / static_cast<double>(std::max(1, height()));
    viewCenterRow_ += fracRow * viewPartH_;
    viewCenterCol_ += fracCol * viewPartH_ * winAspect;
    // 防止图像被平移出视野：中心限制在图像范围内
    viewCenterRow_ = std::clamp(viewCenterRow_, 0.0, static_cast<double>(imgH_));
    viewCenterCol_ = std::clamp(viewCenterCol_, 0.0, static_cast<double>(imgW_));
    render();
}

void ImageViewWidget::zoomIn()   { zoomBy(0.8);  }
void ImageViewWidget::zoomOut()  { zoomBy(1.25); }
void ImageViewWidget::panLeft()  { panBy(0.0, -0.2); }
void ImageViewWidget::panRight() { panBy(0.0,  0.2); }
void ImageViewWidget::panUp()    { panBy(-0.2, 0.0); }
void ImageViewWidget::panDown()  { panBy( 0.2, 0.0); }

void ImageViewWidget::fitWindow() {
    fitMode_ = true;
    computeFitView();
    render();
}

void ImageViewWidget::originalSize() {
    // 原始大小：1 图像像素 = 1 屏幕像素（显示高度 = 窗口高度），以图像中心为基准
    fitMode_   = false;
    viewPartH_ = std::max(1, height());
    if (imgW_ > 0 && imgH_ > 0) {
        viewCenterRow_ = imgH_ / 2.0;
        viewCenterCol_ = imgW_ / 2.0;
    }
    render();
}

void ImageViewWidget::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    if (window_) {
        try {
            const QSize nativeSize = nativeClientSize(this);
            window_->SetWindowExtents(0, 0, nativeSize.width(), nativeSize.height());
        } catch (HException&) {}
        render();
    }
}

void ImageViewWidget::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    ensureWindow();
    render();
}

bool ImageViewWidget::nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) {
#ifdef _WIN32
    if (eventType != "windows_generic_MSG" || !hasImage_ || !isVisible()) return false;
    auto* msg = static_cast<MSG*>(message);

    // 右键按住平移。HALCON 使用子窗口接收鼠标消息，因此通过屏幕坐标判断消息是否
    // 落在本控件或其子窗口上，而不依赖 msg->hwnd。
    if (msg->message == WM_RBUTTONDOWN) {
        POINT screenPt{};
        ::GetCursorPos(&screenPt);
        HWND self = reinterpret_cast<HWND>(winId());
        HWND under = ::WindowFromPoint(screenPt);
        if (!self || (under != self && !::IsChild(self, under))) return false;
        panning_ = true;
        lastPanScreenPos_ = QPoint(screenPt.x, screenPt.y);
        ::SetCapture(msg->hwnd);
        setCursor(Qt::ClosedHandCursor);
        if (result) *result = 0;
        return true;
    }
    if (msg->message == WM_MOUSEMOVE && panning_) {
        POINT screenPt{};
        ::GetCursorPos(&screenPt);
        const QPoint current(screenPt.x, screenPt.y);
        const QPoint delta = current - lastPanScreenPos_;
        lastPanScreenPos_ = current;

        HWND self = reinterpret_cast<HWND>(winId());
        RECT rc{};
        if (self && ::GetClientRect(self, &rc)) {
            const double physW = std::max<LONG>(1, rc.right - rc.left);
            const double physH = std::max<LONG>(1, rc.bottom - rc.top);
            // 拖动内容的方向应与鼠标一致，故视图中心朝反方向移动。
            panBy(-delta.y() / physH, -delta.x() / physW);
        }
        if (result) *result = 0;
        return true;
    }
    if (msg->message == WM_RBUTTONUP && panning_) {
        panning_ = false;
        if (::GetCapture()) ::ReleaseCapture();
        unsetCursor();
        if (result) *result = 0;
        return true;
    }

    if (msg->message != WM_MOUSEWHEEL) return false;

    // WM_MOUSEWHEEL 的 lParam 为屏幕坐标；判断光标是否落在本控件（含 HALCON 子窗口）上
    const POINT screenPt{ GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam) };
    HWND self  = reinterpret_cast<HWND>(winId());
    HWND under = ::WindowFromPoint(screenPt);
    if (!self || (under != self && !::IsChild(self, under))) return false;

    // 屏幕坐标 → 本控件物理客户区坐标，再换算到 Qt 逻辑像素（兼容高 DPI 缩放）
    POINT clientPt = screenPt;
    ::ScreenToClient(self, &clientPt);
    RECT rc{};
    ::GetClientRect(self, &rc);
    const double physW = std::max<LONG>(1, rc.right - rc.left);
    const double physH = std::max<LONG>(1, rc.bottom - rc.top);
    const double pxCol = clientPt.x * (width()  / physW);
    const double pxRow = clientPt.y * (height() / physH);

    // 上滚放大（factor<1），下滚缩小；按滚动量指数缩放
    const short delta = GET_WHEEL_DELTA_WPARAM(msg->wParam);
    const double factor = std::pow(0.9, delta / 120.0);
    zoomAtPixel(factor, pxCol, pxRow);

    if (result) *result = 0;
    return true;   // 消费该消息，避免同时滚动其它控件
#else
    Q_UNUSED(eventType); Q_UNUSED(message); Q_UNUSED(result);
    return false;
#endif
}

} // namespace ui
