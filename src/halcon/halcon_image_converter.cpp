#include "halcon_image_converter.h"
#include "halcon_exception_util.h"

using namespace HalconCpp;

namespace halcon {

bool readImageFile(const std::string& path,
                   HObject& outImage,
                   int& width, int& height, int& channels,
                   std::string& err) {
    try {
        // 读取图像
        ReadImage(&outImage, path.c_str());

        // 查询尺寸
        HTuple w, h;
        GetImageSize(outImage, &w, &h);
        width  = static_cast<int>(w[0].L());
        height = static_cast<int>(h[0].L());

        // 查询通道数
        HTuple ch;
        CountChannels(outImage, &ch);
        channels = static_cast<int>(ch[0].L());

        return true;
    } catch (HException& e) {
        err = formatException(e);
        return false;
    }
}

} // namespace halcon
