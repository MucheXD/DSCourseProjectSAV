#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class ASelectionSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Selection Sort"; }

private:
    void sort() override;
};
}  // namespace SortAlgorithm
