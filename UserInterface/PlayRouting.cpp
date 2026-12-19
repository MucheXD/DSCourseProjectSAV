#include "PlayRouting.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "AlgImpls/AHeapSort.hpp"
#include "AlgImpls/AIntroSort.hpp"
#include "AlgImpls/AMergeSort.hpp"
#include "AlgImpls/AQuickSort.hpp"
#include "util/QuickSort.hpp"

using Color = TerminalUI::RenderStyle::Color;
using Flag = TerminalUI::RenderStyle::Flag;
using SortAlgorithm::SortRouter;

PlayRouting::PlayRouting() : Layout(false) {
    loadButton.setColorTheme(Color::Green);
    startButton.setColorTheme(Color::Green);
    stopButton.setColorTheme(Color::Red);
    backButton.setColorTheme(Color::Red);
    loadButton.setDisabled(true);
    samples = std::make_unique<TerminalUI::WSelector>(
        std::vector<std::string>{"No samples"});
    samples->setDisabled(true);
    loadButton.setOnClick([this] { load(); });
    startButton.setOnClick([this] { start(); });
    stopButton.setOnClick([this] { stop(); });
    backButton.setOnClick([this] {
        loaded = false;
        hasRouteDisplay = false;
        input.clear();
        rows = {};
        results.clear();
        completed = 0;
        published = 0;
        refreshControls();
        refresh();
    });
    controls.addChild(&pathHint, 1);
    controls.addChild(samples.get(), 1);
    controls.addChild(&loadButton);
    for (int i = 0; i < Columns; ++i) {
        table.addChild(&lists[i], 1);
        constexpr const char* titles[] = {"Algorithm", "Time(ms)", "Comp",
                                          "Swap",      "RAM(B)",   "Loop"};
        lists[i].getHeader().setText(titles[i]);
        lists[i].getHeader().setDisabled(true);
    }
    constexpr const char* featureHeaders[] = {
        "n",       "Asc runs", "Desc runs", "Eq runs",
        "Longest", "Offset",   "Distinct",  "Scan(ms)"};
    for (std::size_t i = 0; i < featureLists.size(); ++i) {
        featureLists[i].getHeader().setText(featureHeaders[i]);
        featureLists[i].getHeader().setDisabled(true);
        featureLists[i].append("0");
        features.addChild(&featureLists[i], 1);
    }
    routes.addSpacer({0, 1});
    for (auto& row : ruleRows) routes.addChild(&row.row);
    routes.addSpacer({0, 1});
    content.addChild(&features, 1);
    content.addChild(&routes);
    addSpacer({0, 1});
    addChild(&controls);
    addSpacer({0, 1});
    addChild(&content);
    addChild(&table);
    addSpacer();
    const std::filesystem::path directory{"data"};
    std::error_code ec;
    if (std::filesystem::is_directory(directory, ec)) {
        for (const auto& entry :
             std::filesystem::directory_iterator(directory, ec))
            if (!ec && entry.is_regular_file())
                sampleFiles.push_back(entry.path());
    }
    util::quickSort(sampleFiles.begin(), sampleFiles.end());
    if (!sampleFiles.empty()) {
        std::vector<std::string> names;
        for (const auto& file : sampleFiles)
            names.push_back(file.filename().string());
        samples->setOptions(std::move(names));
        samples->setDisabled(false);
        loadButton.setDisabled(false);
    }
    refreshControls();
    refresh();
}

PlayRouting::~PlayRouting() {
    if (worker.joinable()) {
        worker.request_stop();
        worker.join();
    }
}

int PlayRouting::repetitionCount(std::size_t size) {
    if (size < 2) return 1;
    return std::max(
        1, static_cast<int>(std::ceil(
               5000000.0 / (size * std::log10(static_cast<double>(size))))));
}

std::vector<SortAlgorithm::SortElement> PlayRouting::readSample(
    const std::filesystem::path& path) const {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Unable to open sample");
    std::vector<SortAlgorithm::SortElement> values;
    int value;
    while (file >> value) values.emplace_back(value);
    if (!file.eof())
        throw std::runtime_error(
            "Sample must contain whitespace-separated integers");
    if (values.empty()) throw std::runtime_error("Sample is empty");
    return values;
}

void PlayRouting::load() {
    if (!samples || samples->getIndex() >= sampleFiles.size()) return;
    std::vector<SortAlgorithm::SortElement> loadedInput;
    try {
        loadedInput = readSample(sampleFiles[samples->getIndex()]);
    } catch (const std::exception& error) {
        input.clear();
        loaded = false;
        hasRouteDisplay = false;
        pathHint.setText(std::string("  ") + error.what());
        rows = {};
        results.clear();
        completed = 0;
        published = 0;
        refreshControls();
        refresh();
        return;
    }
    input = std::move(loadedInput);
    pathHint.setText("  Place samples under /data");
    loaded = true;
    hasRouteDisplay = false;
    repetitions = repetitionCount(input.size());
    rows = {};
    results.clear();
    completed = 0;
    published = 0;
    routeReady = false;
    displayedFeatures = {};
    displayedRoute = SortRouter::Route::Pending;
    routeStats = {};
    refreshControls();
    refresh();
}

void PlayRouting::refreshControls() {
    controls.clearChildren();
    if (running) {
        controls.addChild(&progress, 1);
        controls.addChild(&stopButton);
    } else if (loaded) {
        sampleLabel.setText("  n=" + std::to_string(input.size()) +
                            " | repetitions=" + std::to_string(repetitions));
        controls.addChild(&sampleLabel, 1);
        controls.addChild(&startButton);
        controls.addChild(&backButton, 0);
    } else {
        controls.addChild(&pathHint, 1);
        controls.addChild(samples.get(), 1);
        controls.addChild(&loadButton);
    }
}

void PlayRouting::start() {
    if (!loaded || running) return;
    rows = {};
    completed = 0;
    published = 0;
    hasRouteDisplay = false;
    routeReady = false;
    results.resize(algorithmCount * static_cast<std::size_t>(repetitions));
    running = true;
    refreshControls();
    refresh();
    worker = std::jthread([this](std::stop_token token) { benchmark(token); });
}

void PlayRouting::benchmark(std::stop_token token) {
    SortRouter router;
    router.setData(input);
    if (!router.analyze(token)) return;
    routeStats = router.getContext().statistics();
    displayedFeatures = router.getFeatures();
    displayedRoute = router.getDecision();
    routeReady.store(true);
    SortAlgorithm::AHeapSort heap;
    SortAlgorithm::AQuickSort quick;
    SortAlgorithm::AMergeSort merge;
    SortAlgorithm::AIntroSort intro;
    std::array<SortAlgorithm::AlgorithmBase*, algorithmCount> algorithms{
        &router, &heap, &quick, &merge, &intro};
    std::size_t index = 0;
    for (int round = 0; round < repetitions; ++round) {
        for (auto* algorithm : algorithms) {
            if (token.stop_requested()) return;
            algorithm->setData(input);
            if (!algorithm->run(false, token)) return;
            results[index++].stats = algorithm->getContext().statistics();
            published.store(index);
        }
    }
}

void PlayRouting::Row::add(const Stats& stats) {
    ++samples;
    const double elapsed =
        std::chrono::duration<double, std::milli>(stats.elapsed).count();
    values[Time] += (elapsed - values[Time]) / samples;
    values[Comp] += (stats.comparisons - values[Comp]) / samples;
    values[Swap] += (stats.swaps - values[Swap]) / samples;
    values[Loop] += (stats.loopIterations - values[Loop]) / samples;
    values[RAM] =
        std::max(values[RAM], static_cast<double>(stats.auxiliaryBytes));
}

bool PlayRouting::tick() {
    if (!worker.joinable()) return false;
    if (routeReady.exchange(false)) {
        const auto& f = displayedFeatures;
        std::ostringstream scanTime;
        scanTime << std::fixed << std::setprecision(3)
                 << std::chrono::duration<double, std::milli>(
                        routeStats.elapsed)
                        .count();
        const std::array<std::string, 8> values{
            std::to_string(f.n),
            std::to_string(f.ascendingRuns),
            std::to_string(f.descendingRuns),
            std::to_string(f.equalRuns),
            std::to_string(f.longest),
            std::to_string(f.longestStart),
            f.eqEnabled ? std::to_string(f.eq.size())
                        : ">" + std::to_string(f.eqLimit),
            scanTime.str()};
        for (std::size_t i = 0; i < values.size(); ++i) {
            featureLists[i].at(0).setText(values[i]);
        }
        hasRouteDisplay = true;
        refresh();
        return true;
    }
    if (completed < published.load()) {
        const auto available = published.load();
        while (completed < available) {
            rows[completed % algorithmCount].add(results[completed].stats);
            ++completed;
        }
        refresh();
        if (completed == results.size()) {
            worker.join();
            running = false;
            loaded = false;
            refreshControls();
            refresh();
        }
        return true;
    }
    return false;
}

void PlayRouting::stop() {
    if (!worker.joinable()) return;
    worker.request_stop();
    worker.join();
    routeReady = false;
    while (completed < published.load()) {
        rows[completed % algorithmCount].add(results[completed].stats);
        ++completed;
    }
    running = false;
    refreshControls();
    refresh();
}

void PlayRouting::refresh() {
    progress.setProgress(completed, results.size());
    for (auto& list : lists) list.clear();
    constexpr const char* names[] = {"Adaptive Sort", "Heap Sort", "Quick Sort",
                                     "Merge Sort", "Intro Sort"};
    for (std::size_t i = 0; i < algorithmCount; ++i) {
        const auto color =
            i == 0 ? Color::Green : (completed ? Color::White : Color::Gray);
        lists[Name].append(names[i]).setStyle(
            {color, Color::Default,
             i == 0 ? Flag::Bold : static_cast<Flag>(0)});
        for (int col = Time; col < Columns; ++col) {
            std::ostringstream text;
            text << std::fixed << std::setprecision(col == Time ? 3 : 0)
                 << rows[i].values[col];
            lists[col]
                .append(text.str())
                .setStyle({rows[i].samples && rows[i].samples >= repetitions
                               ? Color::White
                               : Color::Gray});
        }
    }
    const auto style =
        (completed || hasRouteDisplay) ? Color::Default : Color::Gray;
    if (!hasRouteDisplay) {
        for (auto& list : featureLists) list.at(0).setText("0");
    }
    for (auto& list : featureLists) list.at(0).setStyle({style});
    for (std::size_t i = 0; i < ruleRows.size(); ++i) {
        const auto color =
            hasRouteDisplay &&
                    static_cast<int>(displayedRoute) == static_cast<int>(i + 1)
                ? Color::Green
                : style;
        ruleRows[i].rule.setStyle({color});
        ruleRows[i].arrow.setStyle({color});
        ruleRows[i].algorithm.setStyle({color});
    }
}
