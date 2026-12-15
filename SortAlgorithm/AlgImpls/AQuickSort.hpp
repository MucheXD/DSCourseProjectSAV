#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class AQuickSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Quick Sort"; }

private:
    void sort() override;
    void partitionSort(std::size_t first, std::size_t last);
};
}  // namespace SortAlgorithm
