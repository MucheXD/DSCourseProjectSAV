#include "ANaturalMergeSort.hpp"

#include <stdexcept>
#include <utility>

namespace SortAlgorithm {
using Op = SortContext::Operation;

void ANaturalMergeSort::sort() { natural(descending); }

bool ANaturalMergeSort::run(std::vector<std::size_t> runEnds, bool recording,
                           std::stop_token token) {
    std::size_t previous = 0;
    for (auto end : runEnds) {
        if (end <= previous || end > data.size())
            throw std::invalid_argument("Invalid natural merge run endpoint");
        previous = end;
    }
    if (!runEnds.empty() && previous != data.size())
        throw std::invalid_argument("Natural merge runs must cover all data");
    suppliedRunEnds = std::move(runEnds);
    return AlgorithmBase::run(recording, token);
}

void ANaturalMergeSort::reverse(std::size_t first, std::size_t last) {
    while (first < last && first < --last && !canceled()) {
        context.record(Op::Loop, 1);
        std::swap(data[first], data[last]);
        context.record(Op::Swap, {first, last});
        ++first;
    }
}

void ANaturalMergeSort::natural(bool descending) {
    auto runEnds = std::exchange(suppliedRunEnds, {});
    const auto n = data.size();
    if (canceled()) return;
    auto ordered = [&](std::size_t a, std::size_t b) {
        context.record(Op::Compare, {a, b});
        return descending ? data[a] >= data[b] : data[a] <= data[b];
    };
    if (runEnds.empty() && n) {
        for (std::size_t i = 1; i < n; ++i) {
            if (canceled()) return;
            context.record(Op::Loop, 3);
            if (!ordered(i - 1, i)) runEnds.push_back(i);
        }
        runEnds.push_back(n);
    }
    const auto runBytes = runEnds.capacity() * sizeof(std::size_t);
    context.record(Op::AuxiliaryBytes, runBytes);
    std::vector<SortElement> buffer;
    while (runEnds.size() > 1 && !canceled()) {
        context.record(Op::Loop, 1);
        std::size_t first = 0;
        std::size_t output = 0;
        for (std::size_t i = 0; i + 1 < runEnds.size(); i += 2) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            const auto mid = runEnds[i];
            const auto last = runEnds[i + 1];
            if (!buffer.capacity()) {
                buffer.reserve(n);
                context.record(Op::AuxiliaryBytes,
                               runBytes + buffer.capacity() * sizeof(SortElement));
            }
            context.record(Op::Merge, {first, mid, last - 1});
            buffer.clear();
            auto left = first, right = mid;
            while (left < mid || right < last) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                const bool takeLeft =
                    right == last || (left < mid && ordered(left, right));
                buffer.push_back(data[takeLeft ? left++ : right++]);
            }
            for (auto value : buffer) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                data[first] = value;
                context.record(Op::Write, {first});
                ++first;
            }
            runEnds[output++] = last;
        }
        if (runEnds.size() % 2) runEnds[output++] = runEnds.back();
        runEnds.resize(output);
    }
    if (descending) reverse(0, n);
}

}  // namespace SortAlgorithm
