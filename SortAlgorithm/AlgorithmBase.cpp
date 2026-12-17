#include "AlgorithmBase.hpp"

#include <utility>

namespace SortAlgorithm {
void AlgorithmBase::setData(std::vector<SortElement> input) {
    data = std::move(input);
    context.reset(false);
}

bool AlgorithmBase::run(bool recording, std::stop_token token) {
    cancelToken = token;
    context.reset(recording);
    context.record(SortContext::Operation::Initial);
    context.record(SortContext::Operation::FunctionEnter);
    sort();
    context.record(SortContext::Operation::FunctionLeave);
    if (cancelToken.stop_requested()) return false;
    context.record(SortContext::Operation::Finished);
    return true;
}

const std::vector<SortElement>& AlgorithmBase::getData() const { return data; }
std::vector<SortElement> AlgorithmBase::takeData() {
    std::vector<SortElement> result;
    result.swap(data);
    return result;
}

const SortContext& AlgorithmBase::getContext() const { return context; }
}  // namespace SortAlgorithm
