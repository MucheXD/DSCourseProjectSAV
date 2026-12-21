#pragma once
#include <array>
#include <atomic>
#include <thread>

#include "SortContext.hpp"
#include "Widgets/WList.hpp"
#include "Widgets/WProgress.hpp"
#include "Widgets/WSelector.hpp"
#include "util/RandomGenerator.hpp"

class RankMode : public TerminalUI::Layout {
public:
    RankMode();
    bool tick();
    void stop();

private:
    enum Column {
        Name,
        Time,
        Comp,
        Swap,
        RAM,
        Func,
        Loop,
        FDepth,
        LDepth,
        Columns
    };
    static constexpr std::size_t algorithmCount = 12;
    using Stats = SortAlgorithm::SortContext::Statistics;
    struct Row {
        std::string name;
        bool stable = false;
        int samples = 0;
        std::array<double, Columns> values{};
        void add(const Stats& stats);
    };
    void start();
    void showControls(bool running);
    void refresh();
    void benchmark(std::stop_token token, int size);
    void consume();

    TerminalUI::Layout controls, table;
    TerminalUI::WButton startButton{"Start"}, stopButton{"Stop"};
    TerminalUI::WSelector sizes{{"10,000", "20,000", "50,000"}, 1};
    TerminalUI::WSelector rounds{{"Run Once", "3 Round", "5 Round"}};
    TerminalUI::WProgress progress;
    std::array<TerminalUI::WList, Columns> lists;
    std::array<Row, algorithmCount> rows;
    int key = Time;
    bool ascending = true;
    int repetitions = 1;
    std::size_t completed = 0;

    // 固定轮序，工作线程只写一次，发布后由 UI 线程读取。
    struct Sample {
        std::string name;
        bool stable;
        Stats stats;
    };
    std::vector<Sample> results;
    std::atomic_size_t published{0};
    std::jthread worker;
    RandomGenerator random;
};
