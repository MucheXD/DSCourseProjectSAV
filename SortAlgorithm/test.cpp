#include <algorithm>
#include <chrono>
#include <future>
#include <limits>
#include <random>
#include <stop_token>
#include <thread>

#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"
#include "AlgImpls/ASelectionSort.hpp"
#include "AlgImpls/AQuickSort.hpp"
#include "AlgImpls/AMergeSort.hpp"
#include "AlgImpls/AShellSort.hpp"
#include "AlgImpls/AHeapSort.hpp"
#include "AlgImpls/ARadixSort.hpp"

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
    trace.record(Type::Pivot, {0});
    trace.record(Type::Compare, {0, 2});
    trace.record(Type::Write, {1});
    trace.record(Type::ClearPivot, {0});
    if (trace.atStep(1).type != Type::Compare ||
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

    ASelectionSort selection;
    AQuickSort quick;
    AMergeSort merge;
    AlgorithmBase* added[] = {&selection, &quick, &merge};
    const std::vector<SortElement> cases[] = {
        {}, {1}, {1, 2, 3}, {4, 3, 2, 1}, {2, 2, 2}, {0, -3, 5, 0, 2, -3}};
    for (auto* algorithm : added) {
        for (const auto& values : cases) {
            auto expected = values;
            std::sort(expected.begin(), expected.end());
            algorithm->setData(values);
            algorithm->run(true);
            const auto& ctx = algorithm->getContext();
            if (algorithm->getData() != expected ||
                ctx.atStep(0).snapshot != values ||
                ctx.atStep(ctx.stepCount() - 1).snapshot != expected)
                return 9;
            if (values.size() > 1) {
                const auto event = algorithm == &quick ? Type::Pivot :
                                   algorithm == &merge ? Type::Merge : Type::MarkSorted;
                bool found = false;
                for (std::size_t i = 0; i < ctx.stepCount(); ++i)
                    if (ctx.atStep(i).type == event) found = true;
                if (!found) return 10;
            }
            algorithm->setData(values);
            algorithm->run(false);
            if (algorithm->getData() != expected || ctx.stepCount()) return 11;
        }
    }

    AShellSort shell;
    AHeapSort heap;
    ARadixSort radix;
    AlgorithmBase* newAlgorithms[] = {&shell, &heap, &radix};
    std::vector<std::vector<SortElement>> newCases = {
        {}, {0}, {1, 2, 3}, {4, 3, 2, 1}, {2, 2, 2},
        {0, -3, 5, 0, 2, -3},
        {std::numeric_limits<int>::min(), std::numeric_limits<int>::max(),
         -1, 0, 1, std::numeric_limits<int>::min()}};
    std::mt19937 generator(42);
    std::uniform_int_distribution<int> distribution(-10000, 10000);
    std::vector<SortElement> randomValues;
    for (int i = 0; i < 200; ++i) randomValues.emplace_back(distribution(generator));
    newCases.push_back(randomValues);
    for (auto* algorithm : newAlgorithms) {
        for (const auto& values : newCases) {
            auto expected = values;
            std::sort(expected.begin(), expected.end());
            for (bool recording : {false, true}) {
                algorithm->setData(values);
                if (!algorithm->run(recording) || algorithm->getData() != expected)
                    return 16;
                const auto& context = algorithm->getContext();
                if (recording && (context.atStep(0).snapshot != values ||
                    context.atStep(context.stepCount() - 1).snapshot != expected))
                    return 17;
                if (!recording && context.stepCount()) return 18;
            }
        }
        std::stop_source source;
        source.request_stop();
        algorithm->setData({3, 2, 1});
        if (algorithm->run(true, source.get_token()) ||
            algorithm->getData() != std::vector<SortElement>{3, 2, 1}) return 19;
    }

    // 协作取消：提前取消时五算法均应返回 false，且尚未改动数据。
    {
        AlgorithmBase* all[] = {&bubble, &insertion, &selection, &quick, &merge};
        const std::vector<SortElement> input{5, 4, 3, 2, 1};
        for (auto* algorithm : all) {
            std::stop_source src;
            src.request_stop();
            algorithm->setData(input);
            if (algorithm->run(true, src.get_token())) return 12;
            if (algorithm->getData() != input) return 13;
        }
    }

    // 运行中取消：应能及时中断并返回 false，而不是阻塞到排序完成。
    {
        AlgorithmBase* all[] = {&bubble, &insertion, &selection, &quick, &merge};
        const std::size_t n = 100000;
        std::vector<SortElement> big;
        big.reserve(n);
        for (std::size_t i = 0; i < n; ++i)
            big.emplace_back(static_cast<int>(n - i));
        for (auto* algorithm : all) {
            algorithm->setData(big);
            std::stop_source src;
            auto fut = std::async(std::launch::async, [&] {
                return algorithm->run(false, src.get_token());
            });
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            src.request_stop();
            if (fut.wait_for(std::chrono::seconds(5)) !=
                std::future_status::ready)
                return 14;
            if (fut.get()) return 15;
        }
    }
}
