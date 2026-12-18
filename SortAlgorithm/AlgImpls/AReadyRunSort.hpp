#pragma once

#include <stop_token>
#include <vector>

#include "SortContext.hpp"

namespace SortAlgorithm {
// 专用于路由器识别出的长就绪区间；不作为通用排序算法使用。
class AReadyRunSort {
public:
    static bool sort(std::vector<SortElement>& data, std::size_t readyFirst,
                     std::size_t readyLast, SortContext& context,
                     std::stop_token token = {});
    static std::vector<SortElement> sort(std::vector<SortElement> input,
                                         std::size_t readyFirst,
                                         std::size_t readyLast,
                                         std::stop_token token = {});
};
}  // namespace SortAlgorithm
