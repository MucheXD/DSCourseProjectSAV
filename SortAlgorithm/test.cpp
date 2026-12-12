#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"

using namespace SortAlgorithm;

int main() {
    ABubbleSort bubble;
    AInsertionSort insertion;
    AlgorithmBase* algorithms[] = {&bubble, &insertion};
    using Type = SortContext::Type;
    for (auto* algorithm : algorithms) {
        algorithm->setData({3, 2, 1});
        algorithm->run(true);
        const auto& ctx = algorithm->getContext();
        const auto& stats = ctx.statistics();
        if (algorithm->getData() != std::vector<SortElement>{1, 2, 3} ||
            stats.comparisons != 3 || stats.maxLoopDepth != 2 ||
            stats.functionCalls != 1 || stats.maxFunctionDepth != 1)
            return 1;
        if (ctx.step(1).markedIndices !=
                std::vector<Type>{Type::Compare, Type::Compare, Type::None} ||
            ctx.step(0).snapshot != std::vector<SortElement>{3, 2, 1} ||
            ctx.step(ctx.stepCount() - 1).markedIndices !=
                std::vector<Type>(3, Type::MarkSorted))
            return 2;
        if (algorithm == &bubble) {
            if (stats.swaps != 3 ||
                ctx.step(6).markedIndices[2] != Type::MarkSorted)
                return 3;
        } else if (stats.writes != 5 ||
                   ctx.step(2).markedIndices[1] != Type::Write)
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
