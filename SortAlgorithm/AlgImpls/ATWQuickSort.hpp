#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class ATWQuickSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Three-Way Quick Sort"; }

private:
    void sort() override;
    void quick(std::size_t first, std::size_t last);
};
}  // namespace SortAlgorithm
