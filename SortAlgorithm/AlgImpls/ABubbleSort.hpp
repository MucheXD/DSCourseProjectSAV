#pragma once

#include "AlgorithmBase.hpp"
namespace SortAlgorithm {
class ABubbleSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Bubble Sort"; }

private:
    void sort() override;
};
}  // namespace SortAlgorithm
