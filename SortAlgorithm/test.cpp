#include <algorithm>
#include <chrono>
#include <future>
#include <limits>
#include <random>
#include <stdexcept>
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
#include "AlgImpls/AReadyRunSort.hpp"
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
    // 二路快排继续处理等值元素，三路快排一轮就能排除整个等值区。
    const std::vector<SortElement> equalKeys(64, SortElement{7});
    quick.setData(equalKeys);
    threeWay.setData(equalKeys);
    if (!quick.run(false) || !threeWay.run(false) ||
        quick.getContext().statistics().comparisons <= equalKeys.size() - 1 ||
        threeWay.getContext().statistics().comparisons != equalKeys.size() - 1)
        return 82;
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

    // 四个段只识别一次；显式端点完全省去段内扫描。
    for (bool recording : {false, true}) {
        const std::vector<SortElement> values{6, 7, 4, 5, 2, 3, 0, 1};
        natural.setData(values);
        if (!natural.run(recording) ||
            natural.getContext().statistics().comparisons != 15 ||
            natural.getContext().statistics().writes != 16)
            return 73;
        natural.setData(values);
        if (!natural.run(std::vector<std::size_t>{2, 4, 6, 8}, recording) ||
            natural.getContext().statistics().comparisons != 8 ||
            !std::is_sorted(natural.getData().begin(), natural.getData().end()))
            return 74;
        // 显式端点仅供一次运行使用，包括提前取消的运行。
        if (!natural.run(recording) ||
            natural.getContext().statistics().comparisons != 7)
            return 75;
        std::stop_source source;
        source.request_stop();
        natural.setData(values);
        if (natural.run(std::vector<std::size_t>{2, 4, 6, 8}, recording,
                        source.get_token()))
            return 76;
        AlgorithmBase& base = natural;
        base.setData({2, 0, 1});
        if (!base.run(recording) ||
            base.getData() != std::vector<SortElement>{0, 1, 2})
            return 77;
    }
    for (const auto& ends :
         std::vector<std::vector<std::size_t>>{{0, 3}, {2, 2, 3}, {4}, {2}}) {
        natural.setData({2, 0, 1});
        try {
            natural.run(ends);
            return 78;
        } catch (const std::invalid_argument&) {
        }
    }
    for (bool descending : {false, true}) {
        ANaturalMergeSort child(descending);
        const std::vector<SortElement> values =
            descending ? std::vector<SortElement>{1, 0, 3, 2, 3}
                       : std::vector<SortElement>{2, 3, 0, 1, 0};
        auto expected = values;
        std::sort(expected.begin(), expected.end());
        child.setData(values);
        if (!child.run(std::vector<std::size_t>{2, 4, 5}, true) ||
            child.getData() != expected)
            return 81;
    }
    // 路由子算法必须直接使用扫描端点，而非重新识别输入。
    for (bool descending : {false, true}) {
        std::vector<SortElement> values;
        std::vector<std::size_t> ends;
        for (int block = 6; block >= 0; --block) {
            for (int j = 0; j < 8; ++j) values.emplace_back(block * 8 + j);
            ends.push_back(values.size());
        }
        if (descending) std::reverse(values.begin(), values.end());
        for (bool recording : {false, true}) {
            router.setData(values);
            if (!router.analyze()) return 79;
            const auto scanComparisons =
                router.getContext().statistics().comparisons;
            ANaturalMergeSort child(descending);
            child.setData(values);
            if (!child.run(ends, recording) || !router.run(recording) ||
                router.getDecision() != (descending
                                             ? SortRouter::Route::ReverseNatural
                                             : SortRouter::Route::Natural) ||
                router.getData() != child.getData() ||
                router.getContext().statistics().comparisons !=
                    scanComparisons +
                        child.getContext().statistics().comparisons)
                return 80;
        }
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
    if (!check({4, 1, 2, 3, 3, 5, 0}, Route::Insertion) ||
        router.getFeatures().longestStart != 1 ||
        !check({0, 5, 4, 3, 2, 1, 6}, Route::Insertion) ||
        !check({2, -1, -1, 3}, Route::Insertion))
        return 21;
    const auto& f = router.getFeatures();
    if (f.ascendingRuns != 2 || f.descendingRuns != 2 || f.equalRuns != 3 ||
        f.eq.size() != 3 || f.eq.front().value != -1 || f.eq.front().count != 2)
        return 22;
    for (auto [n, limit] : {std::pair{512, 56}, std::pair{20000, 1399}}) {
        std::vector<SortElement> edge;
        for (int i = 0; i < n; ++i) edge.emplace_back(i % limit);
        if (!check(edge, Route::Eq) ||
            f.eq.size() != static_cast<std::size_t>(limit))
            return 85;
        edge.back() = SortElement{limit};
        if (!check(edge, Route::Natural) || f.eqEnabled || !f.eq.empty())
            return 86;
    }
    std::vector<SortElement> atLimit;
    for (int i = 0; i < 3200; ++i)
        atLimit.emplace_back(((i * 13) % 32 - 16) * 256);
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
        for (int j = 0; j < 40; ++j) repeats.emplace_back(blocks.back());
    }
    {
        std::vector<SortElement> values{0, 2, 2, 3, 8, 1, 7};
        SortContext trace(values);
        trace.reset(false);
        if (!AReadyRunSort::sort(values, 2, 5, trace) ||
            values != std::vector<SortElement>{0, 1, 2, 2, 3, 7, 8})
            return 73;
    }
    if (!check(blocks, Route::Natural) || f.eqEnabled) return 23;
    std::reverse(blocks.begin(), blocks.end());
    if (!check(blocks, Route::ReverseNatural) || !check(repeats, Route::Eq) ||
        !check(alternating, Route::Intro) || !check(almost, Route::Insertion))
        return 24;

    repeats.push_back(repeats.back());
    if (!check(repeats, Route::Eq)) return 81;
    std::vector<SortElement> boundaryRuns;
    for (int i = 0; i < 50; ++i) {
        for (int repeat = 0; repeat < 2; ++repeat) boundaryRuns.emplace_back(i);
        for (int repeat = 0; repeat < 2; ++repeat)
            boundaryRuns.emplace_back(99 - i);
    }
    if (!check(boundaryRuns, Route::Intro) ||
        router.getFeatures().equalRuns != 100 ||
        router.getFeatures().ascendingRuns != 50 ||
        router.getFeatures().descendingRuns != 51)
        return 84;

    // 路由记录与具体算法记录独立，然后汇总为连续的操作历史。
    {
        auto normalized = almost;
        std::reverse(normalized.begin() + 1, normalized.end());
        router.setData(almost);
        if (!router.run(true)) return 26;
        const auto& total = router.getContext();
        if (total.stepCount() == 0 || total.statistics().writes == 0 ||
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
