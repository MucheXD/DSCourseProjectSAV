#include "AInsertionSort.hpp"

namespace SortAlgorithm {
void AInsertionSort::sort() {
    for (std::size_t i = 1; i < data.size(); ++i) {
        if (canceled()) return;
        context.record(SortContext::Operation::Loop, 1);
        const auto key = data[i];
        context.record(SortContext::Operation::AuxiliaryBytes, sizeof(key));
        auto j = i;
        // 先定位再移动，让比较帧始终能指向原位置上的 key。
        while (j > 0) {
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
}  // namespace SortAlgorithm
