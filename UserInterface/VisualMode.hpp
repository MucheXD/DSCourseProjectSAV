#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AHeapSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"
#include "AlgImpls/AIntroSort.hpp"
#include "AlgImpls/AMergeSort.hpp"
#include "AlgImpls/ANaturalMergeSort.hpp"
#include "AlgImpls/AQuickSort.hpp"
#include "AlgImpls/ARadixSort.hpp"
#include "AlgImpls/ASelectionSort.hpp"
#include "AlgImpls/AShellSort.hpp"
#include "AlgImpls/ATWQuickSort.hpp"
#include "SortRouter.hpp"
#include "util/RandomGenerator.hpp"
#include "Widgets/Layout.hpp"
#include "Widgets/WButton.hpp"
#include "Widgets/WColoredBar.hpp"
#include "Widgets/WCounter.hpp"
#include "Widgets/WLabel.hpp"
#include "Widgets/WSelector.hpp"
#include "Widgets/WSpace.hpp"

class VisualMode : public TerminalUI::Layout {
public:
    VisualMode();
    void pause();
    bool tick();

private:
    using Clock = std::chrono::steady_clock;
    enum class State { Idle, Manual, Playing };
    State state = State::Idle;
    Clock::time_point deadline{};
    int speed = 1;
    std::size_t step = 0;
    SortAlgorithm::ABubbleSort bubble;
    SortAlgorithm::AInsertionSort insertion;
    SortAlgorithm::ASelectionSort selection;
    SortAlgorithm::AQuickSort quick;
    SortAlgorithm::AMergeSort merge;
    SortAlgorithm::AShellSort shell;
    SortAlgorithm::AHeapSort heap;
    SortAlgorithm::ARadixSort radix;
    SortAlgorithm::ANaturalMergeSort naturalMerge;
    SortAlgorithm::ATWQuickSort threeWayQuick;
    SortAlgorithm::AIntroSort intro;
    SortAlgorithm::SortRouter adaptive;
    SortAlgorithm::AlgorithmBase* const algorithms[12] = {
        &bubble, &insertion, &selection, &quick, &merge, &shell, &heap, &radix,
        &naturalMerge, &threeWayQuick, &intro, &adaptive};
    TerminalUI::WSelector algorithmSelector{[this] {
        std::vector<std::string> names;
        for (auto* item : algorithms) names.emplace_back(item->getName());
        return names;
    }()};
    SortAlgorithm::AlgorithmBase* algorithm = nullptr;
    RandomGenerator random;

    void start();
    void animate();
    void showStep();
    void setState(State next);
    static TerminalUI::RenderStyle textStyle(
        TerminalUI::RenderStyle::Color fg, bool bold = false);
    static TerminalUI::RenderStyle::Color markColor(
        SortAlgorithm::SortContext::Mark mark);

    TerminalUI::WButton startButton{"START"};
    TerminalUI::WButton pauseButton{"Pause"};
    TerminalUI::WButton endButton{"End"};
    TerminalUI::WSpace buttonGap3{{2, 1}};
    TerminalUI::WSpace panelGapTop{{0, 1}};
    TerminalUI::Layout chartArea{false};
    TerminalUI::Layout panelRow{true};
    TerminalUI::WSpace panelPadLeft{{2, 1}};
    TerminalUI::WColoredBar panel;
    TerminalUI::WSpace panelPadRight{{2, 1}};
    TerminalUI::WSpace panelGapBottom{{0, 1}};
    TerminalUI::Layout legendRow{true};
    TerminalUI::WSpace legendPadLeft{{2, 1}};
    TerminalUI::WLabel legendLabels[7];

    TerminalUI::WSpace statsGap{{0, 1}};
    TerminalUI::Layout statsRow{true};
    TerminalUI::WSpace statsPadLeft{{2, 1}};
    TerminalUI::Layout compareGroup{true};
    TerminalUI::WLabel compareLabel{"Comp： "};
    TerminalUI::WCounter compareValue;
    TerminalUI::WLabel compareUnit{" 次"};
    TerminalUI::Layout swapGroup{true};
    TerminalUI::WLabel swapLabel{"Swap： "};
    TerminalUI::WCounter swapValue;
    TerminalUI::WLabel swapUnit{" 次"};
    TerminalUI::Layout writeGroup{true};
    TerminalUI::WLabel writeLabel{"Write： "};
    TerminalUI::WCounter writeValue;
    TerminalUI::WLabel writeUnit{" 次"};
    TerminalUI::WSpace statsPadRight{{2, 1}};

    TerminalUI::WSpace buttonGapTop{{0, 1}};
    TerminalUI::Layout buttonRow{true};
    TerminalUI::WSpace buttonPadLeft{{2, 1}};
    TerminalUI::WButton speedButton{"Animate"};
    TerminalUI::WSpace buttonGap1{{2, 1}};
    TerminalUI::WButton prevButton{"Prev"};
    TerminalUI::WSpace buttonGap2{{2, 1}};
    TerminalUI::WButton nextButton{"Next"};
    TerminalUI::WSpace buttonPadRight{{2, 1}};

    TerminalUI::WSpace bottomPad{{0, 1}};
};
