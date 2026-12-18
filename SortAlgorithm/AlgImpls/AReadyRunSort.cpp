#include "AReadyRunSort.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "AIntroSort.hpp"

namespace SortAlgorithm {
std::vector<SortElement> AReadyRunSort::sort(std::vector<SortElement> input,
                                             std::size_t readyFirst,
                                             std::size_t readyLast,
                                             std::stop_token token) {
    SortContext context(input);
    context.reset(false);
    if (!sort(input, readyFirst, readyLast, context, token)) return {};
    return input;
}

bool AReadyRunSort::sort(std::vector<SortElement>& data, std::size_t readyFirst,
                         std::size_t readyLast, SortContext& context,
                         std::stop_token token) {
    using Op = SortContext::Operation;
    if (readyFirst >= readyLast || readyLast > data.size())
        throw std::out_of_range("ready interval must be non-empty and in range");
    for (auto i = readyFirst + 1; i < readyLast; ++i)
        if (static_cast<int>(data[i - 1]) > static_cast<int>(data[i]))
            throw std::invalid_argument("ready interval must be sorted");
    if (token.stop_requested()) return false;

    std::vector<SortElement> pending;
    pending.reserve(data.size() - (readyLast - readyFirst));
    pending.insert(pending.end(), data.begin(), data.begin() + readyFirst);
    pending.insert(pending.end(), data.begin() + readyLast, data.end());
    context.record(Op::AuxiliaryBytes, pending.capacity() * sizeof(SortElement));
    if (!pending.empty()) {
        AIntroSort sorter;
        sorter.setData(std::move(pending));
        const bool completed = sorter.run(false, token);
        context.addStatistics(sorter.getContext());
        pending = sorter.takeData();
        if (!completed) return false;
    }

    // Binary-search the ready run's insertion boundary for every sorted pending
    // item, then merge by those monotone boundaries into one output buffer.
    std::vector<std::size_t> boundaries;
    boundaries.reserve(pending.size());
    for (const auto& item : pending) {
        if (token.stop_requested()) return false;
        auto lo = readyFirst, hi = readyLast;
        while (lo < hi) {
            const auto mid = lo + (hi - lo) / 2;
            context.record(Op::Compare, {mid});
            if (static_cast<int>(data[mid]) <= static_cast<int>(item))
                lo = mid + 1;
            else
                hi = mid;
        }
        boundaries.push_back(lo);
    }

    std::vector<SortElement> output;
    output.reserve(data.size());
    std::size_t item = 0;
    for (std::size_t pos = readyFirst; pos < readyLast; ++pos) {
        if (token.stop_requested()) return false;
        context.record(Op::Loop, 1);
        while (item < pending.size() && boundaries[item] <= pos)
            output.push_back(pending[item++]);
        output.push_back(data[pos]);
    }
    output.insert(output.end(), pending.begin() + item, pending.end());
    std::copy(output.begin(), output.end(), data.begin());
    for (std::size_t i = 0; i < data.size(); ++i)
        context.record(Op::Write, {i});
    context.record(Op::AuxiliaryBytes,
                   pending.capacity() * sizeof(SortElement) +
                       boundaries.capacity() * sizeof(std::size_t) +
                       output.capacity() * sizeof(SortElement));
    return true;
}
}  // namespace SortAlgorithm
