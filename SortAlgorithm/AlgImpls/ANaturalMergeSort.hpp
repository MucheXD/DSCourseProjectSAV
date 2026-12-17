#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class ANaturalMergeSort : public AlgorithmBase {
public:
    explicit ANaturalMergeSort(bool descending = false) : descending(descending) {}
    std::string_view getName() const override { return "Natural Merge Sort"; }

private:
    bool descending;
    void sort() override;
    void reverse(std::size_t first, std::size_t last);
    void natural(bool descending);
 };
}  // namespace SortAlgorithm
