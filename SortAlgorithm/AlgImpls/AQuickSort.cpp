#include "AQuickSort.hpp"

#include <utility>

namespace SortAlgorithm {
void AQuickSort::sort() {
    if (canceled() || data.size() <= 1) return;
    partitionSort(0, data.size());
}

void AQuickSort::partitionSort(std::size_t first, std::size_t last) {
    using Op = SortContext::Operation;
    if (canceled()) return;
    context.record(Op::FunctionEnter);
    auto exchange = [this](std::size_t a, std::size_t b) {
        if (a == b) return;
        std::swap(data[a], data[b]);
        context.record(Op::Swap, {a, b});
    };
    // 只递归较短分区，较长分区留在当前栈帧处理。
    while (last - first > 1) {
        if (canceled()) break;
        context.record(Op::Loop, 1);
        const auto pivot = last - 1;
        exchange(first + (last - first) / 2, pivot);
        context.record(Op::Pivot, {pivot});
        auto left = first, right = pivot;
        // [left, right) 尚未分类；两侧扫描都在等值处停下，避免重复值偏向同一侧。
        while (left < right && !canceled()) {
            while (left < right && !canceled()) {
                context.record(Op::Loop, 2);
                context.record(Op::Compare, {left, pivot});
                if (int(data[left]) >= int(data[pivot])) break;
                ++left;
            }
            while (left < right && !canceled()) {
                context.record(Op::Loop, 2);
                context.record(Op::Compare, {right - 1, pivot});
                if (int(data[right - 1]) <= int(data[pivot])) break;
                --right;
            }
            if (left < right && !canceled()) {
                exchange(left, --right);
                if (left < right) ++left;
            }
        }
        if (canceled()) break;
        context.record(Op::ClearPivot, {pivot});
        exchange(left, pivot);
        context.record(Op::MarkSorted, {left});
        if (left - first < last - (left + 1)) {
            if (left - first > 1) partitionSort(first, left);
            first = left + 1;
        } else {
            if (last - (left + 1) > 1) partitionSort(left + 1, last);
            last = left;
        }
    }
    context.record(Op::FunctionLeave);
}
}  // namespace SortAlgorithm
