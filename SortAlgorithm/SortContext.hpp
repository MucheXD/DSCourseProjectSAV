#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "SortElement.hpp"

namespace SortAlgorithm {
class SortContext {
public:
    enum class Operation {
        Initial,
        Finished,
        Compare,
        Swap,
        Write,
        Merge,
        Pivot,
        ClearPivot,
        MarkSorted,
        FunctionEnter,
        FunctionLeave,
        Loop,
        AuxiliaryBytes
    };
    enum class Mark { None, Compare, Swap, Write, Merge, Pivot, Sorted };

    struct Step {
        Operation type;
        std::vector<SortElement> snapshot;
        std::vector<Mark> markedIndices;
        std::uint64_t comparisons, swaps, writes;
    };

    struct Statistics {
        std::uint64_t comparisons = 0, swaps = 0, writes = 0;
        std::uint64_t functionCalls = 0, loopIterations = 0;
        std::size_t maxFunctionDepth = 0, maxLoopDepth = 0;
        std::size_t auxiliaryBytes = 0;
        std::chrono::steady_clock::duration elapsed{};
    };

    explicit SortContext(const std::vector<SortElement>& source)
        : data(source) {}
    SortContext(std::vector<SortElement>&&) = delete;
    SortContext(const SortContext&) = delete;
    SortContext& operator=(const SortContext&) = delete;

    void reset(bool enableRecording);
    const Statistics& statistics() const { return stats; }
    void record(Operation type,
                std::initializer_list<std::size_t> indices = {});
    void record(Operation type, std::size_t value);

    // 汇入子算法统计和中间帧，调用方负责记录整体的起止帧。
    // 子算法函数深度相对于当前活动函数层级计算。
    void add(const SortContext& child);

    // 辅助数组的帧下标不对应主数组，只合并统计。
    void addStatistics(const SortContext& child);

    bool isRecording() const { return recording; }
    const Step& atStep(std::size_t index) const {
        return sortHistory.at(index);
    }
    std::size_t stepCount() const { return sortHistory.size(); }

private:
    const std::vector<SortElement>& data;
    std::vector<Mark> persistentMarks;
    std::chrono::steady_clock::time_point start;
    Statistics stats;
    bool recording = false;
    std::size_t currentFunctionDepth = 0;
    std::vector<Step> sortHistory;
};
}  // namespace SortAlgorithm
