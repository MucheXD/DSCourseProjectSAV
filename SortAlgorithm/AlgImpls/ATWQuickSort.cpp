#include "ATWQuickSort.hpp"

#include <bit>
#include <compare>
#include <utility>

namespace SortAlgorithm {
using Op = SortContext::Operation;

void ATWQuickSort::sort() { quick(0, data.size()); }

void ATWQuickSort::quick(std::size_t first, std::size_t last) {
    auto exchange = [&](std::size_t a, std::size_t b) {
        if (a == b) return;
        std::swap(data[a], data[b]);
        context.record(Op::Swap, {a, b});
    };
    while (last - first > 1 && !canceled()) {
        context.record(Op::Loop, 1);
        const auto pivot = last - 1;
        exchange(first + (last - first) / 2, pivot);
        context.record(Op::Pivot, {pivot});
        auto low = first, high = pivot, i = first;
        while (i < high) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            context.record(Op::Compare, {i, pivot});
            const auto order = static_cast<int>(data[i]) <=> static_cast<int>(data[pivot]);
            if (order < 0) {
                exchange(low++, i++);
            } else if (order > 0) {
                exchange(i, --high);
            } else {
                ++i;
            }
        }
        context.record(Op::ClearPivot, {pivot});
        exchange(high++, pivot);
        auto a = first, b = low;
        if (low - first < last - high) {
            first = high;
        } else {
            a = high;
            b = last;
            last = low;
        }
        if (b - a > 1) {
            context.record(Op::FunctionEnter);
            quick(a, b);
            context.record(Op::FunctionLeave);
        }
    }
}

}  // namespace SortAlgorithm
