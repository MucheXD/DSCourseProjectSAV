#include "AShellSort.hpp"

namespace SortAlgorithm {
void AShellSort::sort() {
    using Op = SortContext::Operation;
    for (std::size_t gap = data.size() / 2; gap > 0; gap /= 2) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        for (std::size_t i = gap; i < data.size(); ++i) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            auto key = data[i];
            context.record(Op::AuxiliaryBytes, sizeof(key));
            auto j = i;
            while (j >= gap) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                context.record(Op::Compare, {j - gap, i});
                if (data[j - gap] <= key) break;
                j -= gap;
            }
            for (auto k = i; k > j; k -= gap) {
                if (canceled()) return;
                context.record(Op::Loop, 3);
                data[k] = data[k - gap];
                context.record(Op::Write, {k});
            }
            if (j != i) {
                data[j] = key;
                context.record(Op::Write, {j});
            }
        }
    }
}
}
