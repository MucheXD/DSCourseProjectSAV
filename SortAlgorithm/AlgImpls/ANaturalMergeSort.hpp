#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class ANaturalMergeSort : public AlgorithmBase {
public:
    explicit ANaturalMergeSort(bool descending = false) : descending(descending) {}
    std::string_view getName() const override { return "Natural Merge Sort"; }
    using AlgorithmBase::run;
    // 本次运行的段右开端点；须严格递增并以 data.size() 结尾。
    // 调用方保证各段按构造时指定的方向有序；空表表示自动识别。
    bool run(std::vector<std::size_t> runEnds, bool recording = false,
             std::stop_token token = {});

private:
    bool descending;
    std::vector<std::size_t> suppliedRunEnds;
    void sort() override;
    void reverse(std::size_t first, std::size_t last);
    void natural(bool descending);
};
}  // namespace SortAlgorithm
