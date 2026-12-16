#include "AMergeSort.hpp"

namespace SortAlgorithm {
void AMergeSort::sort() {
    if (canceled() || data.size() < 2) return;
    std::vector<SortElement> buffer;
    buffer.reserve(data.size());
    context.record(SortContext::Operation::AuxiliaryBytes,
                   buffer.capacity() * sizeof(SortElement));
    mergeSort(0, data.size(), buffer);
}

void AMergeSort::mergeSort(std::size_t first, std::size_t last,
                           std::vector<SortElement>& buffer) {
    using Op = SortContext::Operation;
    if (canceled()) return;
    context.record(Op::FunctionEnter);
    const auto mid = first + (last - first) / 2;
    if (mid - first > 1 && !canceled()) mergeSort(first, mid, buffer);
    if (!canceled() && last - mid > 1) mergeSort(mid, last, buffer);
    if (canceled()) {
        context.record(Op::FunctionLeave);
        return;
    }

    // 比较完成后再写回，保证比较帧中的两个下标仍指向原值。
    context.record(Op::Merge, {first, mid, last - 1});
    buffer.clear();
    auto left = first, right = mid;
    while (left < mid || right < last) {
        if (canceled()) break;
        context.record(Op::Loop, 1);
        if (left < mid && right < last)
            context.record(Op::Compare, {left, right});
        if (right == last || (left < mid && data[left] <= data[right]))
            buffer.push_back(data[left++]);
        else
            buffer.push_back(data[right++]);
    }
    for (auto i = first; i < last; ++i) {
        if (canceled()) break;
        context.record(Op::Loop, 1);
        data[i] = buffer[i - first];
        context.record(Op::Write, {i});
    }
    context.record(Op::FunctionLeave);
}
}  // namespace SortAlgorithm
