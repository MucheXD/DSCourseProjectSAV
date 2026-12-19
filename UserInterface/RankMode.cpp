#include "util/QuickSort.hpp"
#include "RankMode.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"
#include "AlgImpls/AIntroSort.hpp"
#include "AlgImpls/AMergeSort.hpp"
#include "AlgImpls/ANaturalMergeSort.hpp"
#include "AlgImpls/AShellSort.hpp"
#include "AlgImpls/AHeapSort.hpp"
#include "AlgImpls/ARadixSort.hpp"
#include "AlgImpls/AQuickSort.hpp"
#include "AlgImpls/ASelectionSort.hpp"
#include "AlgImpls/ATWQuickSort.hpp"
#include "SortRouter.hpp"

using Color = TerminalUI::RenderStyle::Color;

RankMode::RankMode() : Layout(false) {
    startButton.setColorTheme(Color::Green);
    stopButton.setColorTheme(Color::Red);
    startButton.setOnClick([this] { start(); });
    stopButton.setOnClick([this] { stop(); });
    showControls(false);
    for (int i = 0; i < Columns; ++i) {
        lists[i].getHeader().setOnClick([this, i] {
            ascending = key != i || !ascending;
            key = i;
            refresh();
        });
        table.addChild(&lists[i], 1);
    }
    refresh();
    addSpacer({0, 1});
    addChild(&controls);
    addSpacer({0, 1});
    addChild(&table);
    addSpacer();
}

void RankMode::showControls(bool running) {
    controls.clearChildren();
    if (running) {
        controls.addChild(&progress, 1);
        controls.addChild(&stopButton);
    } else {
        controls.addChild(&startButton, 1);
        controls.addChild(&sizes, 1);
        controls.addChild(&rounds, 1);
    }
}

void RankMode::start() {
    constexpr int counts[] = {10000, 20000, 50000};
    constexpr int runs[] = {1, 3, 5};
    repetitions = runs[rounds.getIndex()];
    rows = {};
    completed = 0;
    published = 0;
    results.resize(algorithmCount * repetitions);
    refresh();
    showControls(true);
    worker =
        std::jthread([this, size = counts[sizes.getIndex()]](
                         std::stop_token token) { benchmark(token, size); });
}

void RankMode::benchmark(std::stop_token token, int size) {
    using namespace SortAlgorithm;
    AQuickSort quick;
    AMergeSort merge;
    AInsertionSort insertion;
    ASelectionSort selection;
    ABubbleSort bubble;
    AShellSort shell;
    AHeapSort heap;
    ARadixSort radix;
    ANaturalMergeSort naturalMerge;
    ATWQuickSort threeWayQuick;
    AIntroSort intro;
    SortRouter adaptive;
    const std::pair<AlgorithmBase*, bool> algorithms[] = {{&quick, false},
                                                          {&merge, true},
                                                          {&insertion, true},
                                                          {&selection, false},
                                                          {&bubble, true},
                                                          {&shell, false},
                                                          {&heap, false},
                                                          {&radix, true},
                                                          {&naturalMerge, true},
                                                          {&threeWayQuick, false},
                                                          {&intro, false},
                                                          {&adaptive, false}};
    static_assert(std::size(algorithms) == algorithmCount);
    std::vector<SortElement> input;
    input.reserve(size);
    std::size_t index = 0;
    for (int round = 0; round < repetitions; ++round) {
        input.clear();
        for (int value : random.integers(size, 1, size))
            input.emplace_back(value);
        for (auto [algorithm, stable] : algorithms) {
            if (token.stop_requested()) return;
            algorithm->setData(input);
            if (!algorithm->run(false, token)) return;
            results[index] = {std::string(algorithm->getName()), stable,
                              algorithm->getContext().statistics()};
            published.store(++index);
        }
    }
}

void RankMode::consume() {
    auto& sample = results[completed];
    auto& row = rows[completed % algorithmCount];
    row.name = sample.name;
    row.stable = sample.stable;
    row.add(sample.stats);
    ++completed;
}

bool RankMode::tick() {
    if (!worker.joinable() || completed == published.load()) return false;
    consume();
    if (completed == results.size()) {
        worker.join();
        showControls(false);
    }
    refresh();
    return true;
}

void RankMode::stop() {
    if (!worker.joinable()) return;
    worker.request_stop();
    worker.join();
    while (completed < published.load()) consume();
    showControls(false);
    refresh();
}

void RankMode::Row::add(const Stats& stats) {
    ++samples;
    auto mean = [&](Column column, double value) {
        values[column] += (value - values[column]) / samples;
    };
    mean(Time,
         std::chrono::duration<double, std::milli>(stats.elapsed).count());
    mean(Comp, stats.comparisons);
    mean(Swap, stats.swaps);
    mean(Func, stats.functionCalls);
    mean(Loop, stats.loopIterations);
    auto peak = [&](Column column, double value) {
        values[column] = std::max(values[column], value);
    };
    peak(RAM, stats.auxiliaryBytes);
    peak(FDepth, stats.maxFunctionDepth);
    peak(LDepth, stats.maxLoopDepth);
}

void RankMode::refresh() {
    progress.setProgress(completed, results.size());
    constexpr const char* titles[] = {"AlgName", "Time(ms)", "Comp",
                                      "Swap",    "RAM(B)",   "Func",
                                      "Loop",    "FDepth",   "LDepth"};
    for (int i = 0; i < Columns; ++i) {
        lists[i].clear();
        std::string title = titles[i];
        if (i == key) title += ascending ? "^" : "v";
        lists[i].getHeader().setText(title);
    }
    std::vector<const Row*> order;
    for (const auto& row : rows)
        if (row.samples) order.push_back(&row);
    util::quickSort(order.begin(), order.end(), [this](auto a, auto b) {
        // Preserve the original row order on ties in either direction.
        if (key == Name ? a->name == b->name : a->values[key] == b->values[key])
            return a < b;
        if (!ascending) std::swap(a, b);
        return key == Name ? a->name < b->name
                           : a->values[key] < b->values[key];
    });
    for (const Row* row : order) {
        lists[Name].append(row->name).setStyle(
            {row->stable ? Color::Aqua : Color::White});
        for (int i = Time; i < Columns; ++i) {
            std::ostringstream text;
            const double value = row->values[i];
            const int digits =
                i == Time ? 3 : (value == std::round(value) ? 0 : 2);
            text << std::fixed << std::setprecision(digits) << value;
            lists[i]
                .append(text.str())
                .setStyle({row->samples < repetitions ? Color::Gray
                                                      : Color::Default});
        }
    }
}
