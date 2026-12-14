#include "AlgorithmBase.hpp"

#include <utility>

namespace SortAlgorithm {
void AlgorithmBase::setData(std::vector<SortElement> input) {
    data = std::move(input);
    context.reset(false);
}

void AlgorithmBase::run(bool recording) {
    context.reset(recording);
    context.record(SortContext::Operation::Initial);
    context.record(SortContext::Operation::FunctionEnter);
    sort();
    context.record(SortContext::Operation::FunctionLeave);
    context.record(SortContext::Operation::Finished);
}

const std::vector<SortElement>& AlgorithmBase::getData() const { return data; }
const SortContext& AlgorithmBase::getContext() const { return context; }
}  // namespace SortAlgorithm
