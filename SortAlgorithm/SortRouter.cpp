#include "SortRouter.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <compare>
#include <cstdint>
#include <memory>
#include <utility>

#include "AlgImpls/AIntroSort.hpp"
#include "AlgImpls/ANaturalMergeSort.hpp"
#include "AlgImpls/AReadyRunSort.hpp"
#include "AlgImpls/ATWQuickSort.hpp"

namespace SortAlgorithm {
using Op = SortContext::Operation;

namespace {
// 用半载的连续槽换取较短的线性探测；N 次更新不再二分，只对 K 个键排序一次。
struct EqTable {
    using Entry = SortRouter::Entry;
    std::vector<Entry> slots;
    std::vector<SortElement> keys;

    explicit EqTable(std::size_t limit) : slots(std::bit_ceil(2 * limit)) {
        keys.reserve(limit);
    }

    Entry& find(int value, SortContext& context,
                std::initializer_list<std::size_t> indices) {
        // 混合高低位，避免等间距整数在掩码取址后集中到同一槽。
        auto h = static_cast<std::uint32_t>(value);
        h = (h ^ (h >> 16)) * 0x7feb352du;
        h = (h ^ (h >> 15)) * 0x846ca68bu;
        h ^= h >> 16;
        const auto mask = slots.size() - 1;
        auto pos = h & mask;
        while (slots[pos].count) {
            context.record(Op::Loop, 2);
            context.record(Op::Compare, indices);
            if (slots[pos].value == value) break;
            pos = (pos + 1) & mask;
        }
        return slots[pos];
    }

    bool add(int value, std::size_t limit, SortContext& context,
             std::size_t i) {
        auto& entry = find(value, context, {i});
        if (!entry.count) {
            if (keys.size() == limit) return false;
            keys.emplace_back(value);
            entry.value = value;
        }
        ++entry.count;
        return true;
    }
};
}  // namespace

void SortRouter::scan() {
    ascendingRunEnds.clear();
    descendingRunEnds.clear();
    auto& f = features;
    f.n = data.size();
    f.eqLimit = f.n < 2
                    ? 16
                    : std::max<std::size_t>(
                          16, static_cast<std::size_t>(f.n / std::log2(f.n)));
    const auto retainedRunBytes =
        (ascendingRunEnds.capacity() + descendingRunEnds.capacity()) *
        sizeof(std::size_t);
    context.record(Op::AuxiliaryBytes, retainedRunBytes);
    if (!f.n) return;
    EqTable table(std::min(f.n, f.eqLimit));
    auto bytes = table.slots.capacity() * sizeof(Entry) +
                 table.keys.capacity() * sizeof(SortElement);
    context.record(Op::AuxiliaryBytes, bytes + retainedRunBytes);
    f.ascendingRuns = f.descendingRuns = f.equalRuns = 1;
    std::size_t up = 0, down = 0;
    SortElement previous{0};
    for (std::size_t i = 0; i < f.n; ++i) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        const auto value = data[i];
        if (f.eqEnabled) f.eqEnabled = table.add(value, f.eqLimit, context, i);
        if (i) {
            context.record(Op::Compare, {i - 1, i});
            const auto order = int(value) <=> int(previous);
            if (order < 0) {
                ascendingRunEnds.push_back(i);
                ++f.ascendingRuns;
                up = i;
            } else if (order > 0) {
                descendingRunEnds.push_back(i);
                ++f.descendingRuns;
                down = i;
            }
            if (order != 0) ++f.equalRuns;
        }
        previous = value;
        const auto start = std::min(up, down);
        const auto length = i + 1 - start;
        if (length > f.longest || (length == f.longest && up == start)) {
            f.longest = length;
            f.longestStart = start;
            f.longestDescending = down < up;
        }
    }
    ascendingRunEnds.push_back(f.n);
    descendingRunEnds.push_back(f.n);
    bytes += (ascendingRunEnds.capacity() + descendingRunEnds.capacity()) *
             sizeof(std::size_t);
    context.record(Op::AuxiliaryBytes, bytes);
    if (!f.eqEnabled) return;

    // 单调输入的去重键已有序；其余只排序键，按序回查频数。
    if (f.longest == f.n) {
        if (f.longestDescending)
            std::reverse(table.keys.begin(), table.keys.end());
    } else {
        AIntroSort intro;
        intro.setData(std::move(table.keys));
        const bool done = intro.run(false, cancelToken);
        context.addStatistics(intro.getContext());
        context.record(Op::AuxiliaryBytes,
                       bytes + intro.getContext().statistics().auxiliaryBytes);
        if (!done) return;
        table.keys = intro.takeData();
    }
    f.eq.reserve(table.keys.size());
    context.record(Op::AuxiliaryBytes, bytes + f.eq.capacity() * sizeof(Entry));
    for (auto key : table.keys) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        f.eq.push_back(table.find(key, context, {}));
    }
}

SortRouter::Route SortRouter::choose() const {
    const auto& f = features;
    if (f.longest == f.n) return Route::Ready;
    const auto budget = 2 * (std::bit_width(f.n) - 1);
    if (f.n - f.longest < static_cast<std::size_t>(budget))
        return Route::Insertion;
    if (f.eqEnabled) return Route::Eq;

    const auto few = [n = f.n](std::size_t r) {
        return n != 0 && (r == 0 || r <= (n - 1) / r);
    };
    if (few(f.equalRuns)) return Route::ThreeWayQuick;
    if (few(f.ascendingRuns)) return Route::Natural;
    if (few(f.descendingRuns)) return Route::ReverseNatural;
    return Route::Intro;
}

bool SortRouter::analyze(std::stop_token token) {
    cancelToken = token;
    context.reset(false);
    context.record(Op::Initial);
    features = {};
    decision = Route::Pending;
    scan();
    if (canceled()) return false;
    decision = choose();
    context.record(Op::Finished);
    return true;
}

void SortRouter::sort() {
    features = {};
    decision = Route::Pending;
    scan();
    if (canceled()) return;
    decision = choose();
    const auto& f = features;
    if ((decision == Route::Ready || decision == Route::Insertion) &&
        f.longestDescending)
        for (auto left = f.longestStart, right = left + f.longest;
             left < right && left < --right && !canceled(); ++left) {
            context.record(Op::Loop, 1);
            std::swap(data[left], data[right]);
            context.record(Op::Swap, {left, right});
        }
    if (canceled()) return;
    std::unique_ptr<AlgorithmBase> algorithm;
    switch (decision) {
        case Route::Eq: {
            std::size_t i = 0;
            for (auto [value, count] : f.eq) {
                for (std::size_t j = 0; j < count; ++j) {
                    if (canceled()) return;
                    context.record(Op::Loop, 2);
                    data[i] = value;
                    context.record(Op::Write, {i});
                    ++i;
                }
            }
            return;
        }
        case Route::Insertion:
            AReadyRunSort::sort(data, f.longestStart,
                                f.longestStart + f.longest, context,
                                cancelToken);
            return;
        case Route::ThreeWayQuick:
            algorithm = std::make_unique<ATWQuickSort>();
            break;
        case Route::Natural:
        case Route::ReverseNatural: {
            const bool descending = decision == Route::ReverseNatural;
            ANaturalMergeSort natural(descending);
            natural.setData(takeData());
            const auto retainedBytes =
                (descending ? ascendingRunEnds : descendingRunEnds).capacity() *
                sizeof(std::size_t);
            natural.run(
                std::move(descending ? descendingRunEnds : ascendingRunEnds),
                context.isRecording(), cancelToken);
            context.add(natural.getContext());
            context.record(
                Op::AuxiliaryBytes,
                retainedBytes +
                    natural.getContext().statistics().auxiliaryBytes);
            data = natural.takeData();
            return;
        }
        case Route::Intro:
            algorithm = std::make_unique<AIntroSort>();
            break;
        default:
            return;
    }
    algorithm->setData(takeData());
    algorithm->run(context.isRecording(), cancelToken);
    context.add(algorithm->getContext());
    data = algorithm->takeData();
}
}  // namespace SortAlgorithm
