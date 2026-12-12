#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <vector>
#include <chrono>
#include <cstdint>

#include "SortElement.hpp"

namespace SortAlgorithm {
class SortContext {
public:
    struct Step {
        enum class Type {
            None,       // 无标记
            Compare,    // 比较
            Swap,       // 交换
            Write,      // 写入 / 赋值
            Pivot,      // 基准 / 主元（如快速排序）
            Merge,      // 归并 / 合并（如归并排序）
            MarkSorted  // 标记为已排序
        };
        std::vector<SortElement> snapshot;
        std::vector<Type> markedIndices;
        std::uint64_t comparisons, swaps, writes;
    };
    using Type = Step::Type;

    struct Statistics {
        std::uint64_t comparisons = 0, swaps = 0, writes = 0;
        std::uint64_t functionCalls = 0, loopIterations = 0;
        std::size_t maxFunctionDepth = 0, maxLoopDepth = 0;
        std::size_t auxiliaryBytes = 0;
        std::chrono::steady_clock::duration elapsed{};
    };

    void reset(bool enableRecording);
    const Statistics& statistics() const { return stats; }
    void addComparison() { ++stats.comparisons; }
    void addSwap() { ++stats.swaps; }
    void addWrite() { ++stats.writes; }
    void loop(std::size_t depth) {
        ++stats.loopIterations;
        stats.maxLoopDepth = std::max(stats.maxLoopDepth, depth);
    }
    void enterFunction() {
        ++stats.functionCalls;
        ++currentFunctionDepth;
        stats.maxFunctionDepth = std::max(stats.maxFunctionDepth, currentFunctionDepth);
    }
    void leaveFunction() { --currentFunctionDepth; }
    void reportAuxiliaryBytes(std::size_t liveBytes) {
        stats.auxiliaryBytes = std::max(stats.auxiliaryBytes, liveBytes);
    }
    void setElapsed(std::chrono::steady_clock::duration time) { stats.elapsed = time; }

    bool isRecording() const { return recording; }
    void record(const std::vector<SortElement>& data, Type type = Type::None,
                std::initializer_list<std::size_t> indices = {});
    const Step& step(std::size_t index) const { return sortHistory.at(index); }
    std::size_t stepCount() const { return sortHistory.size(); }

private:
    Statistics stats;
    bool recording = false;
    std::size_t currentFunctionDepth = 0;
    std::vector<Step> sortHistory;
};
}  // namespace SortAlgorithm
