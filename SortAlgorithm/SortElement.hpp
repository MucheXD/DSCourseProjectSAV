#pragma once

namespace SortAlgorithm {

// 对排序元素简单封装
class SortElement {
public:
    SortElement(int value) : value(value) {}
    operator int() const { return value; }
    bool operator==(const SortElement& other) const {
        return value == other.value;
    }

private:
    int value;
};

}  // namespace SortAlgorithm
