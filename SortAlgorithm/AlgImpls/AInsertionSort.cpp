#include "AInsertionSort.hpp"

namespace SortAlgorithm {
void AInsertionSort::sort() {
    using Type = SortContext::Type;
    for (std::size_t i = 1; i < data.size(); ++i) {
        context.loop(1);
        const auto key = data[i];
        context.reportAuxiliaryBytes(sizeof(key));
        auto j = i;
        // 先定位再移动，让比较帧始终能指向原位置上的 key。
        while (j > 0) {
            context.loop(2);
            context.addComparison();
            context.record(data, Type::Compare, {j - 1, i});
            if (data[j - 1] <= key) break;
            --j;
        }
        if (j == i) continue;
        for (auto k = i; k > j; --k) {
            context.loop(2);
            data[k] = data[k - 1];
            context.addWrite();
            context.record(data, Type::Write, {k});
        }
        data[j] = key;
        context.addWrite();
        context.record(data, Type::Write, {j});
    }
}
}  // namespace SortAlgorithm
