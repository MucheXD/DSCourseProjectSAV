#include "SortContext.hpp"

namespace SortAlgorithm {
void SortContext::reset(bool enableRecording) {
    stats = {};
    currentFunctionDepth = 0;
    recording = enableRecording;
    sortHistory.clear();
}

void SortContext::record(const std::vector<SortElement>& data, Type type,
                         std::initializer_list<std::size_t> indices) {
    if (!recording) return;

    Step frame{data, std::vector<Type>(data.size(), Type::None),
               stats.comparisons, stats.swaps, stats.writes};
    // 已就位标记跨帧保留，比较、交换等高亮仅属于当前帧。
    if (!sortHistory.empty()) {
        const auto& previous = sortHistory.back().markedIndices;
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (previous.at(i) == Type::MarkSorted)
                frame.markedIndices[i] = Type::MarkSorted;
        }
    }
    if (type == Type::MarkSorted && indices.size() == 0)
        std::fill(frame.markedIndices.begin(), frame.markedIndices.end(), type);
    for (auto i : indices) frame.markedIndices.at(i) = type;
    sortHistory.push_back(std::move(frame));
}
}  // namespace SortAlgorithm
