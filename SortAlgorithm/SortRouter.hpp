#pragma once

#include "AlgorithmBase.hpp"

namespace SortAlgorithm {
class SortRouter : public AlgorithmBase {
public:
    enum class Route {
        Pending,
        Ready,
        Insertion,
        Eq,
        ThreeWayQuick,
        Natural,
        ReverseNatural,
        Intro
    };
    struct Entry {
        int value;
        std::size_t count;
    };
    struct Features {
        std::size_t n = 0, ascendingRuns = 0, descendingRuns = 0, equalRuns = 0;
        std::size_t longest = 0, longestStart = 0;
        bool longestDescending = false;
        std::size_t eqLimit = 0;
        bool eqEnabled = true;
        std::vector<Entry> eq;
    };

    std::string_view getName() const override { return "Adaptive Sort"; }
    // 最近一次 run 的输入特征和决策，排序后仍可读取。
    const Features& getFeatures() const { return features; }
    Route getDecision() const { return decision; }
    bool analyze(std::stop_token token = {});

private:
    Features features;
    Route decision = Route::Pending;
    std::vector<std::size_t> ascendingRunEnds, descendingRunEnds;
    void scan();
    Route choose() const;
    void sort() override;
};
}  // namespace SortAlgorithm
