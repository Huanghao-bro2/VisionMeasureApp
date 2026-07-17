#pragma once
#include <QString>

namespace tools { class IVisionTool; }
namespace ui { class ImageViewWidget; class ResultTableWidget; }

namespace app {

struct ToolPresentationResult {
    bool handled = false;
    bool success = false;
    QString statusMessage;
};

// 将运行时工具结果转换为 UI 叠加与表格数据；算法层不依赖此类。
class ToolPresentationService {
public:
    void showRoiAndScan(const tools::IVisionTool* tool, ui::ImageViewWidget& view) const;
    void showScan(const tools::IVisionTool* tool, ui::ImageViewWidget& view) const;
    ToolPresentationResult present(const tools::IVisionTool& tool,
                                   ui::ImageViewWidget* imageView,
                                   ui::ResultTableWidget* resultTable,
                                   bool clearOverlays) const;
};

} // namespace app
