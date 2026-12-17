#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class AIntroSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Intro Sort"; }

private:
    void sort() override;
    void quick(std::size_t first, std::size_t last, int depth);
    void insertion(std::size_t first, std::size_t last);
    void heap(std::size_t first, std::size_t last);
 };
}  // namespace SortAlgorithm
