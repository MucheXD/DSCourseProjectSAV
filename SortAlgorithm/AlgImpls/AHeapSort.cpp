#include "AHeapSort.hpp"
#include <utility>

namespace SortAlgorithm {
void AHeapSort::sort() {
    using Op = SortContext::Operation;
    auto sift = [&](std::size_t root, std::size_t end) {
        while (root < end / 2) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            auto child = root * 2 + 1;
            if (child + 1 < end) {
                context.record(Op::Compare, {child, child + 1});
                if (data[child] < data[child + 1]) ++child;
            }
            context.record(Op::Compare, {root, child});
            if (data[root] >= data[child]) break;
            std::swap(data[root], data[child]);
            context.record(Op::Swap, {root, child});
            root = child;
        }
    };
    for (auto i = data.size() / 2; i > 0; --i) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        sift(i - 1, data.size());
    }
    for (auto end = data.size(); end > 1; --end) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        std::swap(data[0], data[end - 1]);
        context.record(Op::Swap, {0, end - 1});
        context.record(Op::MarkSorted, {end - 1});
        sift(0, end - 1);
    }
}
}
