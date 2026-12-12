#include "ABubbleSort.hpp"

#include <utility>

namespace SortAlgorithm {
void ABubbleSort::sort() {
    using Type = SortContext::Type;
    for (auto end = data.size(); end > 1; --end) {
        context.loop(1);
        bool changed = false;
        for (std::size_t j = 1; j < end; ++j) {
            context.loop(2);
            context.addComparison();
            context.record(data, Type::Compare, {j - 1, j});
            if (data[j - 1] > data[j]) {
                std::swap(data[j - 1], data[j]);
                context.addSwap();
                context.record(data, Type::Swap, {j - 1, j});
                changed = true;
            }
        }
        if (!changed) break;
        context.record(data, Type::MarkSorted, {end - 1});
    }
}
}  // namespace SortAlgorithm
