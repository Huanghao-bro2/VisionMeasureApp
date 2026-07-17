// diag/license_check.cpp —— 独立诊断：读一张图验证 HALCON 运行时许可是否可用
#include "HalconCpp.h"
#include <iostream>

using namespace HalconCpp;

int main(int argc, char** argv) {
    const char* path = (argc > 1)
        ? argv[1]
        : "D:/Halconinstall/HALCON-25.11-Progress/examples/images/a01.png";
    try {
        HObject img;
        ReadImage(&img, path);
        HTuple w, h;
        GetImageSize(img, &w, &h);
        std::cout << "OK: HALCON license works. Read image "
                  << w[0].L() << "x" << h[0].L() << "\n";
        return 0;
    } catch (HException& e) {
        std::cout << "HALCON EXCEPTION code=" << e.ErrorCode()
                  << " msg=" << e.ErrorMessage().Text() << "\n";
        return 2;
    }
}
