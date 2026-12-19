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
    const bool recording = context.isRecording();
    if (runEnds.size() > 1) {
        buffer.reserve(n);
        context.record(Op::AuxiliaryBytes,
                       runBytes + buffer.capacity() * sizeof(SortElement));
    }
    while (runEnds.size() > 1 && !canceled()) {
        context.record(Op::Loop, 1);
        buffer.clear();
        std::size_t first = 0;
        std::size_t output = 0;
        for (std::size_t i = 0; i + 1 < runEnds.size(); i += 2) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            const auto mid = runEnds[i];
            const auto last = runEnds[i + 1];
            context.record(Op::Merge, {first, mid, last - 1});
            auto left = first, right = mid;
            while (left < mid || right < last) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                const bool takeLeft =
                    right == last || (left < mid && ordered(left, right));
                buffer.push_back(data[takeLeft ? left++ : right++]);
                if (!recording) context.record(Op::Write, {buffer.size() - 1});
            }
            // Recorded frames snapshot data, so replay still shows each write.
            if (recording) {
                for (auto value : buffer) {
                    if (canceled()) return;
                    context.record(Op::Loop, 3);
                    data[first] = value;
                    context.record(Op::Write, {first});
                    ++first;
                }
                buffer.clear();
            }
            first = last;
            runEnds[output++] = last;
        }
        if (runEnds.size() % 2) {
            const auto last = runEnds.back();
            if (!recording) {
                for (; first < last; ++first) {
                    if (canceled()) return;
                    context.record(Op::Loop, 3);
                    buffer.push_back(data[first]);
                    context.record(Op::Write, {first});
                }
            }
            runEnds[output++] = last;
        }
        if (!recording) data.swap(buffer);
        runEnds.resize(output);
    }
    if (descending) reverse(0, n);
}

}  // namespace SortAlgorithm
