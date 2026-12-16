#pragma once
#include "../AlgorithmBase.hpp"

namespace SortAlgorithm {
class AHeapSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Heap Sort"; }
private:
    void sort() override;
};
}
