#include "ASelectionSort.hpp"

#include <utility>

namespace SortAlgorithm {
void ASelectionSort::sort() {
    using Op = SortContext::Operation;
    for (std::size_t i = 0; i + 1 < data.size(); ++i) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        auto minimum = i;
        for (auto j = i + 1; j < data.size(); ++j) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            context.record(Op::Compare, {minimum, j});
            if (data[j] < data[minimum]) minimum = j;
        }
        if (minimum != i) {
            std::swap(data[i], data[minimum]);
            context.record(Op::Swap, {i, minimum});
        }
        context.record(Op::MarkSorted, {i});
    }
}
}  // namespace SortAlgorithm
