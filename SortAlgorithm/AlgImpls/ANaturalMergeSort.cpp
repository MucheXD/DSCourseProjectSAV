#include "ANaturalMergeSort.hpp"

#include <bit>
#include <utility>

namespace SortAlgorithm {
using Op = SortContext::Operation;

void ANaturalMergeSort::sort() { natural(descending); }

void ANaturalMergeSort::reverse(std::size_t first, std::size_t last) {
    while (first < last && first < --last && !canceled()) {
        context.record(Op::Loop, 1);
        std::swap(data[first], data[last]);
        context.record(Op::Swap, {first, last});
        ++first;
    }
}


void ANaturalMergeSort::natural(bool descending) {
    const auto n = data.size();
    auto ordered = [&](std::size_t a, std::size_t b) {
        context.record(Op::Compare, {a, b});
        return descending ? data[a] >= data[b] : data[a] <= data[b];
    };
    auto runEnd = [&](std::size_t i) {
        while (++i < n && !canceled() && ordered(i - 1, i))
            context.record(Op::Loop, 3);
        return i;
    };
    std::vector<SortElement> buffer;
    while (n > 1 && !canceled()) {
        context.record(Op::Loop, 1);
        auto mid = runEnd(0);
        if (mid == n) break;
        std::size_t first = 0;
        while (mid < n && !canceled()) {
            context.record(Op::Loop, 2);
            const auto last = runEnd(mid);
            if (canceled()) return;
            if (buffer.empty()) {
                buffer.reserve(n);
                context.record(Op::AuxiliaryBytes, n * sizeof(SortElement));
            }
            context.record(Op::Merge, {first, mid, last - 1});
            buffer.clear();
            auto left = first, right = mid;
            while (left < mid || right < last) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                bool takeLeft = right == last || (left < mid && ordered(left, right));
                buffer.push_back(data[takeLeft ? left++ : right++]);
            }
            for (auto value : buffer) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                data[first] = value;
                context.record(Op::Write, {first});
                ++first;
            }
            if (first == n) break;
            mid = runEnd(first);
        }
    }
    if (descending) reverse(0, n);
}


}  // namespace SortAlgorithm
