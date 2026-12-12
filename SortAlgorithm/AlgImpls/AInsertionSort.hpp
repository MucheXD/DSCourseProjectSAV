#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class AInsertionSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Insertion Sort"; }

private:
    void sort() override;
};
}  // namespace SortAlgorithm
