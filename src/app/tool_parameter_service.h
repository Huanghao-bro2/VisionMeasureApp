#pragma once
#include <QString>

class QStackedWidget;
namespace tools { class IVisionTool; }
namespace ui {
class LineToolParamPanel;
class CircleToolParamPanel;
class EdgePairToolParamPanel;
}

namespace app {

// 负责运行时工具与参数面板之间的双向映射，不处理项目保存或运行状态。
class ToolParameterService {
public:
    bool load(const QString& toolId, const tools::IVisionTool& tool,
              ui::LineToolParamPanel* linePanel, ui::CircleToolParamPanel* circlePanel,
              ui::EdgePairToolParamPanel* edgePairPanel, QStackedWidget* stack) const;
    bool apply(tools::IVisionTool& tool,
               ui::LineToolParamPanel* linePanel, ui::CircleToolParamPanel* circlePanel,
               ui::EdgePairToolParamPanel* edgePairPanel) const;
};

} // namespace app
