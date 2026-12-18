#include "AIntroSort.hpp"

#include <bit>
#include <compare>
#include <utility>

namespace SortAlgorithm {
using Op = SortContext::Operation;

void AIntroSort::sort() {
    if (data.size() > 1)
        quick(0, data.size(), 2 * (std::bit_width(data.size()) - 1));
}

void AIntroSort::quick(std::size_t first, std::size_t last, int depth) {
    auto exchange = [&](std::size_t a, std::size_t b) {
        if (a == b) return;
        std::swap(data[a], data[b]);
        context.record(Op::Swap, {a, b});
    };
    while (last - first > 1 && !canceled()) {
        context.record(Op::Loop, 1);
        if (depth >= 0) {
            if (last - first <= 16) return insertion(first, last);
            if (depth-- == 0) return heap(first, last);
        }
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
            quick(a, b, depth);
            context.record(Op::FunctionLeave);
        }
    }
}

void AIntroSort::insertion(std::size_t first, std::size_t last) {
    for (std::size_t i = first + 1; i < last; ++i) {
        if (canceled()) return;
        context.record(SortContext::Operation::Loop, 1);
        const auto key = data[i];
        context.record(SortContext::Operation::AuxiliaryBytes, sizeof(key));
        auto j = i;
        // 先定位再移动，让比较帧始终能指向原位置上的 key。
        while (j > first) {
            if (canceled()) return;
            context.record(SortContext::Operation::Loop, 2);
            context.record(SortContext::Operation::Compare, {j - 1, i});
            if (data[j - 1] <= key) break;
            --j;
        }
        if (j == i) continue;
        for (auto k = i; k > j; --k) {
            if (canceled()) return;
            context.record(SortContext::Operation::Loop, 2);
            data[k] = data[k - 1];
            context.record(SortContext::Operation::Write, {k});
        }
        data[j] = key;
        context.record(SortContext::Operation::Write, {j});
    }
}

void AIntroSort::heap(std::size_t first, std::size_t last) {
    using Op = SortContext::Operation;
    auto sift = [&](std::size_t root, std::size_t end) {
        while (root < end / 2) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            auto child = root * 2 + 1;
            if (child + 1 < end) {
                context.record(Op::Compare, {first + child, first + child + 1});
                if (data[first + child] < data[first + child + 1]) ++child;
            }
            context.record(Op::Compare, {first + root, first + child});
            if (data[first + root] >= data[first + child]) break;
            std::swap(data[first + root], data[first + child]);
            context.record(Op::Swap, {first + root, first + child});
            root = child;
        }
    };
    for (auto i = (last - first) / 2; i > 0; --i) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        sift(i - 1, (last - first));
    }
    for (auto end = (last - first); end > 1; --end) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        std::swap(data[first], data[first + end - 1]);
        context.record(Op::Swap, {first, first + end - 1});
        context.record(Op::MarkSorted, {first + end - 1});
        sift(0, end - 1);
    }
}

}  // namespace SortAlgorithm
