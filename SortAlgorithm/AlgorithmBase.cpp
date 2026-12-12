#include "AlgorithmBase.hpp"

#include <utility>

namespace SortAlgorithm {
void AlgorithmBase::setData(std::vector<SortElement> input) {
    data = std::move(input);
    context.reset(false);
}

void AlgorithmBase::run(bool recording) {
    context.reset(recording);
    context.record(data);
    context.enterFunction();
    const auto start = std::chrono::steady_clock::now();
    sort();
    context.setElapsed(std::chrono::steady_clock::now() - start);
    context.leaveFunction();
    context.record(data, SortContext::Type::MarkSorted);
}

const std::vector<SortElement>& AlgorithmBase::getData() const { return data; }
const SortContext& AlgorithmBase::getContext() const { return context; }
}  // namespace SortAlgorithm
