#include "ABubbleSort.hpp"

#include <utility>

namespace SortAlgorithm {
void ABubbleSort::sort() {
    for (auto end = data.size(); end > 1; --end) {
        if (canceled()) return;
        context.record(SortContext::Operation::Loop, 1);
        bool changed = false;
        for (std::size_t j = 1; j < end; ++j) {
            if (canceled()) return;
            context.record(SortContext::Operation::Loop, 2);
            context.record(SortContext::Operation::Compare, {j - 1, j});
            if (data[j - 1] > data[j]) {
                std::swap(data[j - 1], data[j]);
                context.record(SortContext::Operation::Swap, {j - 1, j});
                changed = true;
            }
        }
        if (!changed) break;
        context.record(SortContext::Operation::MarkSorted, {end - 1});
    }
}
}  // namespace SortAlgorithm
