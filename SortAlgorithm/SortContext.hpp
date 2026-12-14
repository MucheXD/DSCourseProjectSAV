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
