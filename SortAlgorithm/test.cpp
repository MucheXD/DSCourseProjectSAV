#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"

using namespace SortAlgorithm;

int main() {
    ABubbleSort bubble;
    AInsertionSort insertion;
    AlgorithmBase* algorithms[] = {&bubble, &insertion};
    using Type = SortContext::Operation;
    using Mark = SortContext::Mark;
    std::vector<SortElement> input{3, 2, 1};
    SortContext trace(input);
    trace.reset(true);
    trace.record(Operation::Pivot, {0});
    trace.record(Operation::Compare, {0, 2});
    trace.record(Operation::Write, {1});
    trace.record(Operation::ClearPivot, {0});
    if (trace.atStep(1).type != Operation::Compare ||
        trace.atStep(1).comparisons != 1 ||
        trace.atStep(1).markedIndices[0] != Mark::Compare ||
        trace.atStep(2).markedIndices[0] != Mark::Pivot ||
        trace.atStep(3).markedIndices[0] != Mark::None)
        return 8;
    for (auto* algorithm : algorithms) {
        algorithm->setData({3, 2, 1});
        algorithm->run(true);
        const auto& ctx = algorithm->getContext();
        const auto& stats = ctx.statistics();
        if (algorithm->getData() != std::vector<SortElement>{1, 2, 3} ||
            stats.comparisons != 3 || stats.maxLoopDepth != 2 ||
            stats.functionCalls != 1 || stats.maxFunctionDepth != 1)
            return 1;
        if (ctx.atStep(1).markedIndices !=
                std::vector<Mark>{Mark::Compare, Mark::Compare, Mark::None} ||
            ctx.atStep(0).snapshot != std::vector<SortElement>{3, 2, 1} ||
            ctx.atStep(ctx.stepCount() - 1).markedIndices !=
                std::vector<Mark>(3, Mark::Sorted))
            return 2;
        if (algorithm == &bubble) {
            if (stats.swaps != 3 ||
                ctx.atStep(6).markedIndices[2] != Mark::Sorted)
                return 3;
        } else if (stats.writes != 5 ||
                   ctx.atStep(2).markedIndices[1] != Mark::Write)
            return 4;
        algorithm->run(false);
        if (ctx.stepCount() || stats.swaps || stats.writes ||
            stats.comparisons != 2)
            return 5;
        algorithm->setData({});
        algorithm->run(true);
        if (ctx.stepCount() != 2 || stats.comparisons || stats.maxLoopDepth)
            return 6;
        algorithm->setData({0, -1, 0});
        algorithm->run(false);
        if (algorithm->getData() != std::vector<SortElement>{-1, 0, 0})
            return 7;
    }
}
