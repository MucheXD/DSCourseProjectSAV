#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class AMergeSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Merge Sort"; }

private:
    void sort() override;
    void mergeSort(std::size_t first, std::size_t last,
                   std::vector<SortElement>& buffer);
};
}  // namespace SortAlgorithm
