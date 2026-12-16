#pragma once

#include <limits>
#include <type_traits>

namespace SortAlgorithm {

// 对排序元素简单封装
class SortElement {
public:
    SortElement(int value) : value(value) {}
    // 翻转符号位，使无符号键的顺序与有符号整数一致。
    std::make_unsigned_t<int> signedOrder() const {
        return static_cast<std::make_unsigned_t<int>>(value) ^
               (std::make_unsigned_t<int>{1}
                << std::numeric_limits<int>::digits);
    }
    operator int() const { return value; }
    bool operator==(const SortElement& other) const {
        return value == other.value;
    }

private:
    int value;
};

}  // namespace SortAlgorithm
