#include "AQuickSort.hpp"

#include <compare>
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
        auto lower = first, upper = pivot;
        // [lower, i) 等于枢轴，[i, upper) 尚未分类。
        for (auto i = first; i < upper;) {
            if (canceled()) break;
            context.record(Op::Loop, 2);
            context.record(Op::Compare, {i, pivot});
            const auto order = static_cast<int>(data[i]) <=> static_cast<int>(data[pivot]);
            if (order < 0) {
                exchange(lower++, i++);
            } else if (order > 0) {
                exchange(i, --upper);
            } else {
                ++i;
            }
        }
        context.record(Op::ClearPivot, {pivot});
        exchange(upper, pivot);
        for (auto i = lower; i <= upper; ++i) {
            if (canceled()) break;
            context.record(Op::Loop, 2);
            context.record(Op::MarkSorted, {i});
        }
        if (lower - first < last - (upper + 1)) {
            if (lower - first > 1) partitionSort(first, lower);
            first = upper + 1;
        } else {
            if (last - (upper + 1) > 1) partitionSort(upper + 1, last);
            last = lower;
        }
    }
    context.record(Op::FunctionLeave);
}
}  // namespace SortAlgorithm
