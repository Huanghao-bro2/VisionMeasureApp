#include "id_generator.h"
#include <cstdio>
#include <cctype>

namespace common {

std::string IdGenerator::next(const std::string& prefix) {
    int n = ++counters_[prefix];
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%03d", n); // 3 位补零
    return prefix + "_" + buf;
}

void IdGenerator::sync(const std::string& existingId) {
    // 拆分 prefix 与末尾数字：从右向左找最后一个 '_'
    auto pos = existingId.find_last_of('_');
    if (pos == std::string::npos || pos + 1 >= existingId.size())
        return;

    const std::string prefix = existingId.substr(0, pos);
    const std::string numStr = existingId.substr(pos + 1);

    // 校验末段是否为纯数字
    for (char c : numStr) {
        if (!std::isdigit(static_cast<unsigned char>(c)))
            return;
    }

    int num = std::stoi(numStr);
    int& counter = counters_[prefix];
    if (num > counter)
        counter = num;
}

void IdGenerator::reset() {
    counters_.clear();
}

} // namespace common
