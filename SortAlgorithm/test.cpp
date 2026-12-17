#include <algorithm>
#include <chrono>
#include <future>
#include <limits>
#include <random>
#include <stop_token>
#include <thread>

#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AHeapSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"
#include "AlgImpls/AIntroSort.hpp"
#include "AlgImpls/AMergeSort.hpp"
#include "AlgImpls/ANaturalMergeSort.hpp"
#include "AlgImpls/AQuickSort.hpp"
#include "AlgImpls/ARadixSort.hpp"
#include "AlgImpls/ASelectionSort.hpp"
#include "AlgImpls/AShellSort.hpp"
#include "AlgImpls/ATWQuickSort.hpp"
#include "SortRouter.hpp"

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
                const auto event = algorithm == &quick   ? Type::Pivot
                                   : algorithm == &merge ? Type::Merge
                                                         : Type::MarkSorted;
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
    ANaturalMergeSort natural, reverseNatural(true);
    ATWQuickSort threeWay;
    AIntroSort intro;
    SortRouter router;
    AlgorithmBase* newAlgorithms[] = {&shell,   &heap,           &radix,
                                      &natural, &reverseNatural, &threeWay,
                                      &intro,   &router};
    std::vector<std::vector<SortElement>> newCases = {
        {},
        {0},
        {1, 2, 3},
        {4, 3, 2, 1},
        {2, 2, 2},
        {0, -3, 5, 0, 2, -3},
        {std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), -1,
         0, 1, std::numeric_limits<int>::min()}};
    std::mt19937 generator(42);
    std::uniform_int_distribution<int> distribution(-10000, 10000);
    std::vector<SortElement> randomValues;
    for (int i = 0; i < 200; ++i)
        randomValues.emplace_back(distribution(generator));
    newCases.push_back(randomValues);
    for (auto* algorithm : newAlgorithms) {
        for (const auto& values : newCases) {
            auto expected = values;
            std::sort(expected.begin(), expected.end());
            for (bool recording : {false, true}) {
                algorithm->setData(values);
                if (!algorithm->run(recording) ||
                    algorithm->getData() != expected)
                    return 16;
                const auto& context = algorithm->getContext();
                if (recording &&
                    (context.atStep(0).snapshot != values ||
                     context.atStep(context.stepCount() - 1).snapshot !=
                         expected))
                    return 17;
                if (!recording && context.stepCount()) return 18;
            }
        }
        std::stop_source source;
        source.request_stop();
        algorithm->setData({3, 2, 1});
        if (algorithm->run(true, source.get_token()) ||
            algorithm->getData() != std::vector<SortElement>{3, 2, 1})
            return 19;
    }

    // 重复键命中、相邻比较、输出回查各一次。
    for (bool recording : {false, true}) {
        router.setData({7, 7});
        if (!router.run(recording) ||
            router.getContext().statistics().comparisons != 3)
            return 70;
    }

    using Route = SortRouter::Route;
    auto check = [&](std::vector<SortElement> values, Route route) {
        router.setData(values);
        std::sort(values.begin(), values.end());
        return router.run() && router.getDecision() == route &&
               router.getData() == values;
    };
    if (!check({4, 3, 3, 1}, Route::Ready) ||
        !router.getFeatures().longestDescending)
        return 20;
    if (!check({2, -1, -1, 3}, Route::Eq)) return 21;
    const auto& f = router.getFeatures();
    if (f.ascendingRuns != 2 || f.descendingRuns != 2 || f.equalRuns != 3 ||
        f.eq.size() != 3 || f.eq.front().value != -1 || f.eq.front().count != 2)
        return 22;
    std::vector<SortElement> atLimit;
    for (int i = 0; i < 3200; ++i) atLimit.emplace_back(((i * 13) % 32 - 16) * 256);
    if (!check(atLimit, Route::Eq) || f.eq.size() != 32 ||
        router.getContext().statistics().maxFunctionDepth < 2)
        return 71;
    for (const auto& entry : f.eq)
        if (entry.count != 100) return 72;
    std::vector<SortElement> blocks, repeats, alternating, almost{0};
    for (int i = 0; i < 40; ++i) {
        blocks.emplace_back((i + 20) % 40);
        alternating.emplace_back(i % 2 ? 100 - i : i);
        almost.emplace_back(40 - i);
        for (int j = 0; j < 4; ++j) repeats.emplace_back(blocks.back());
    }
    if (!check(blocks, Route::Natural) || f.eqEnabled) return 23;
    std::reverse(blocks.begin(), blocks.end());
    if (!check(blocks, Route::ReverseNatural) ||
        !check(repeats, Route::ThreeWayQuick) ||
        !check(alternating, Route::Intro) || !check(almost, Route::Insertion))
        return 24;

    // 路由记录与具体算法记录独立，然后汇总为连续的操作历史。
    {
        AInsertionSort child;
        auto normalized = almost;
        std::reverse(normalized.begin() + 1, normalized.end());
        child.setData(normalized);
        if (!child.run(true)) return 25;
        router.setData(almost);
        if (!router.run(true)) return 26;
        const auto& total = router.getContext();
        const auto& part = child.getContext();
        if (total.stepCount() < part.stepCount() ||
            total.statistics().comparisons < part.statistics().comparisons ||
            total.statistics().writes != part.statistics().writes ||
            total.atStep(0).snapshot != almost ||
            total.atStep(total.stepCount() - 1).snapshot != router.getData())
            return 27;
        for (std::size_t i = 1; i < total.stepCount(); ++i) {
            const auto& previous = total.atStep(i - 1);
            const auto& current = total.atStep(i);
            if (current.comparisons < previous.comparisons ||
                current.swaps < previous.swaps ||
                current.writes < previous.writes)
                return 28;
        }
    }
    {
        AIntroSort instance;
        instance.setData({3, 1, 2});
        auto moved = instance.takeData();
        if (moved != std::vector<SortElement>{3, 1, 2} ||
            !instance.getData().empty())
            return 29;
    }

    // 协作取消：提前取消时五算法均应返回 false，且尚未改动数据。
    {
        AlgorithmBase* all[] = {&bubble, &insertion, &selection, &quick,
                                &merge};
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
        AlgorithmBase* all[] = {&bubble, &insertion, &selection, &quick,
                                &merge};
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
