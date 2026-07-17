#include "image_manager.h"
#include "halcon/halcon_image_converter.h"
#include "common/app_logger.h"

namespace manager {

bool ImageManager::loadFromFile(const std::string& path, std::string& err) {
    domain::ImageData info;
    info.filePath = path;

    HalconCpp::HObject img;
    int w = 0, h = 0, ch = 0;
    if (!halcon::readImageFile(path, img, w, h, ch, err)) {
        valid_ = false;
        LOG_ERROR("图像加载失败：" + path + " —— " + err);
        return false;
    }

    image_ = img;
    info.width = w;
    info.height = h;
    info.channels = ch;
    info.isValid = true;
    info_ = info;
    valid_ = true;

    LOG_INFO("图像已加载：" + path + "（" + std::to_string(w) + "x" + std::to_string(h)
             + "，" + std::to_string(ch) + " 通道）");
    return true;
}

void ImageManager::clear() {
    image_ = HalconCpp::HObject();
    info_ = domain::ImageData{};
    valid_ = false;
}

} // namespace manager
