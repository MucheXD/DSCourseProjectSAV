#include "ARadixSort.hpp"

#include <array>
#include <limits>

namespace SortAlgorithm {
void ARadixSort::sort() {
    using Op = SortContext::Operation;
    using Key = std::make_unsigned_t<int>;
    if (data.size() < 2 || canceled()) return;
    std::vector<SortElement> buffer(data.size(), SortElement{0});
    std::array<std::size_t, 256> counts{};
    context.record(Op::AuxiliaryBytes,
                   buffer.capacity() * sizeof(SortElement) + sizeof(counts));
    for (int shift = 0; shift < std::numeric_limits<Key>::digits; shift += 8) {
        if (canceled()) return;
        context.record(Op::Loop, 1);
        counts.fill(0);
        for (const auto& element : data) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            ++counts[(element.signedOrder() >> shift) & 255u];
        }
        for (std::size_t i = 1; i < counts.size(); ++i) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            counts[i] += counts[i - 1];
        }
        for (auto i = data.size(); i > 0; --i) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            const auto digit = (data[i - 1].signedOrder() >> shift) & 255u;
            buffer[--counts[digit]] = data[i - 1];
        }
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (canceled()) return;
            context.record(Op::Loop, 2);
            data[i] = buffer[i];
            context.record(Op::Write, {i});
        }
    }
}
}  // namespace SortAlgorithm
