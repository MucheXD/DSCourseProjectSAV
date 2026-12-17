#include "SortContext.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace SortAlgorithm {
void SortContext::reset(bool enableRecording) {
    stats = {};
    currentFunctionDepth = 0;
    recording = enableRecording;
    sortHistory.clear();
    persistentMarks.assign(recording ? data.size() : 0, Mark::None);
}

void SortContext::add(const SortContext& child) {
    if (&child == this)
        throw std::invalid_argument("Cannot sum context into itself");
    if (recording != child.recording)
        throw std::invalid_argument("Recording modes must match");
    const auto base = stats;
    if (recording) {
        for (const auto& original : child.sortHistory) {
            if (original.type == Operation::Initial ||
                original.type == Operation::Finished)
                continue;
            auto step = original;
            step.comparisons += base.comparisons;
            step.swaps += base.swaps;
            step.writes += base.writes;
            sortHistory.push_back(std::move(step));
        }
    }
    addStatistics(child);
}

void SortContext::addStatistics(const SortContext& child) {
    if (&child == this)
        throw std::invalid_argument("Cannot sum context into itself");
    stats.comparisons += child.stats.comparisons;
    stats.swaps += child.stats.swaps;
    stats.writes += child.stats.writes;
    stats.functionCalls += child.stats.functionCalls;
    stats.loopIterations += child.stats.loopIterations;
    stats.maxFunctionDepth =
        std::max(stats.maxFunctionDepth,
                 currentFunctionDepth + child.stats.maxFunctionDepth);
    stats.maxLoopDepth = std::max(stats.maxLoopDepth, child.stats.maxLoopDepth);
    stats.auxiliaryBytes =
        std::max(stats.auxiliaryBytes, child.stats.auxiliaryBytes);
}

void SortContext::record(Operation type, std::size_t value) {
    if (type == Operation::Loop) {
        ++stats.loopIterations;
        stats.maxLoopDepth = std::max(stats.maxLoopDepth, value);
    } else if (type == Operation::AuxiliaryBytes) {
        stats.auxiliaryBytes = std::max(stats.auxiliaryBytes, value);
    } else {
        throw std::invalid_argument("Expected loop depth or auxiliary bytes");
    }
}

void SortContext::record(Operation type,
                         std::initializer_list<std::size_t> indices) {
    Mark mark = Mark::None;
    switch (type) {
        case Operation::FunctionEnter:
            ++stats.functionCalls;
            ++currentFunctionDepth;
            stats.maxFunctionDepth =
                std::max(stats.maxFunctionDepth, currentFunctionDepth);
            return;
        case Operation::FunctionLeave:
            if (!currentFunctionDepth)
                throw std::logic_error("Unmatched function leave");
            --currentFunctionDepth;
            return;
        case Operation::Loop:
        case Operation::AuxiliaryBytes:
            throw std::invalid_argument("Expected numeric argument");
        case Operation::Initial:
            break;
        case Operation::Finished:
            stats.elapsed = std::chrono::steady_clock::now() - start;
            std::fill(persistentMarks.begin(), persistentMarks.end(),
                      Mark::Sorted);
            break;
        case Operation::Compare:
            ++stats.comparisons;
            mark = Mark::Compare;
            break;
        case Operation::Swap:
            ++stats.swaps;
            mark = Mark::Swap;
            break;
        case Operation::Write:
            ++stats.writes;
            mark = Mark::Write;
            break;
        case Operation::Merge:
            mark = Mark::Merge;
            break;
        case Operation::Pivot:
            mark = Mark::Pivot;
            break;
        case Operation::ClearPivot:
            break;
        case Operation::MarkSorted:
            mark = Mark::Sorted;
            break;
    }
    if (recording) {
        // 临时高亮只覆盖本帧，不改变下一帧的持久标记。
        if (type == Operation::Pivot || type == Operation::MarkSorted ||
            type == Operation::ClearPivot) {
            for (auto i : indices) {
                if (type != Operation::ClearPivot ||
                    persistentMarks.at(i) == Mark::Pivot)
                    persistentMarks.at(i) = mark;
            }
        }
        Step frame{type,        data,        persistentMarks, stats.comparisons,
                   stats.swaps, stats.writes};
        if (type != Operation::ClearPivot)
            for (auto i : indices) frame.markedIndices.at(i) = mark;
        sortHistory.push_back(std::move(frame));
    }
    if (type == Operation::Initial) start = std::chrono::steady_clock::now();
}
}  // namespace SortAlgorithm
