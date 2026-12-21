#pragma once

#include <functional>
#include <utility>

namespace util {

template <class It, class Compare = std::less<>>
void quickSort(It first, It last, Compare less = {}) {
    if (last - first < 2) return;

    const auto pivot = first[(last - first - 1) / 2];
    auto left = first, right = last - 1;
    while (true) {
        while (less(*left, pivot)) ++left;
        while (less(pivot, *right)) --right;
        if (left >= right) break;
        std::swap(*left++, *right--);
    }
    quickSort(first, right + 1, less);
    quickSort(right + 1, last, less);
}

}  // namespace util
