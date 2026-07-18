#pragma once
#include <string>
#include "roi_data.h"

namespace domain {
struct TemplateMatchToolParams {
    RoiData roi;
    std::string modelFile;
    double angleStart = -0.35;
    double angleExtent = 0.70;
    double minScore = 0.65;
    // 建模参数：修改后需要重新示教，才会写入 .shm 模型。
    int numLevels = 0;                 // 0 = HALCON 自动金字塔层数
    std::string metric = "use_polarity"; // use_polarity / ignore_global_polarity
    int minContrast = 0;               // 0 = HALCON 自动对比度
    // 运行参数：保存后可直接生效。
    double greediness = 0.90;          // 0 慢且稳，1 快且更激进
    std::string subPixel = "least_squares"; // none / interpolation / least_squares
};
struct TemplateMatchResult {
    bool success = false;
    double row = 0.0, col = 0.0, angle = 0.0, score = 0.0;
    std::string message;
};
} // namespace domain
