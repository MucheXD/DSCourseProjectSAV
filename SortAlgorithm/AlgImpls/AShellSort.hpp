#pragma once
#include "../AlgorithmBase.hpp"

namespace SortAlgorithm {
class AShellSort : public AlgorithmBase {
public:
    std::string_view getName() const override { return "Shell Sort"; }
private:
    void sort() override;
};
}
