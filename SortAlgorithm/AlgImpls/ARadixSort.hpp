#pragma once
#include "../AlgorithmBase.hpp"

namespace SortAlgorithm {
class ARadixSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Radix Sort"; }
private:
    void sort() override;
};
}
