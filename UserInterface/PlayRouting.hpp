#pragma once

#include <array>
#include <atomic>
#include <filesystem>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "SortContext.hpp"
#include "SortRouter.hpp"
#include "Widgets/WLabel.hpp"
#include "Widgets/WList.hpp"
#include "Widgets/WProgress.hpp"
#include "Widgets/WSelector.hpp"

class PlayRouting : public TerminalUI::Layout {
public:
    PlayRouting();
    ~PlayRouting() override;
    bool tick();
    void stop();

private:
    enum Column { Name, Time, Comp, Swap, RAM, Loop, Columns };
    static constexpr std::size_t algorithmCount = 5;
    using Stats = SortAlgorithm::SortContext::Statistics;
    struct Row {
        std::array<double, Columns> values{};
        int samples = 0;
        void add(const Stats& stats);
    };
    struct Sample {
        Stats stats;
    };
    struct RuleRow {
        TerminalUI::WLabel rule;
        TerminalUI::WLabel arrow{
            "→", {}, TerminalUI::WLabel::Alignment::Center};
        TerminalUI::WLabel algorithm;
        TerminalUI::Layout row{true};
        RuleRow(const char* ruleText, const char* algorithmText)
            : rule(ruleText, {}, TerminalUI::WLabel::Alignment::Center),
              algorithm(algorithmText, {},
                        TerminalUI::WLabel::Alignment::Center) {
            row.addChild(&rule, 1);
            row.addChild(&arrow, 0);
            row.addChild(&algorithm, 1);
        }
    };
    void refreshControls();
    void load();
    void start();
    void benchmark(std::stop_token token);
    void refresh();
    std::vector<SortAlgorithm::SortElement> readSample(
        const std::filesystem::path& path) const;
    static int repetitionCount(std::size_t size);

    TerminalUI::Layout controls{true}, content{false}, features{true},
        routes{false}, table{true};
    TerminalUI::WLabel pathHint{"  Place samples under /data"};
    TerminalUI::WLabel sampleLabel;
    std::array<TerminalUI::WList, 8> featureLists;
    std::array<RuleRow, 7> ruleRows{
        {{"Already monotonic (longest = n)", "Ready / reverse"},
         {"Almost monotonic (n-longest < 2*floor(log2(n)))",
          "Ready-run Special Sort"},
         {"Few distinct values (<= max(16, n/log2 n))", "Counting output"},
         {"Few equal runs (< sqrt(n))", "Three-way Quick"},
         {"Few ascending runs (< sqrt(n))", "Natural Merge"},
         {"Few descending runs (< sqrt(n))", "Reverse Natural Merge"},
         {"Otherwise", "Intro Sort"}}};
    std::unique_ptr<TerminalUI::WSelector> samples;
    TerminalUI::WButton loadButton{"Load"}, startButton{"Start"},
        stopButton{"Stop"}, backButton{"Back"};
    TerminalUI::WProgress progress;
    std::array<TerminalUI::WList, Columns> lists;
    std::vector<std::filesystem::path> sampleFiles;
    std::vector<SortAlgorithm::SortElement> input;
    std::array<Row, algorithmCount> rows{};
    std::vector<Sample> results;
    std::atomic_size_t published{0};
    std::atomic_bool routeReady{false};
    SortAlgorithm::SortRouter::Features displayedFeatures;
    SortAlgorithm::SortRouter::Route displayedRoute =
        SortAlgorithm::SortRouter::Route::Pending;
    Stats routeStats{};
    std::jthread worker;
    int repetitions = 0;
    std::size_t completed = 0;
    bool loaded = false;
    bool running = false;
    bool hasRouteDisplay = false;
};
