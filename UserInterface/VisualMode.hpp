#pragma once

#include <string>

#include "Widgets/Layout.hpp"
#include "Widgets/WButton.hpp"
#include "Widgets/WColoredBar.hpp"
#include "Widgets/WLabel.hpp"
#include "Widgets/WSpace.hpp"

#include <chrono>
#include "Widgets/WCounter.hpp"
#include "AlgImpls/ABubbleSort.hpp"
#include "AlgImpls/AInsertionSort.hpp"
#include "Widgets/WSelector.hpp"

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
    TerminalUI::WSelector algorithmSelector{{std::string(bubble.getName()),
                                             std::string(insertion.getName())}};
    SortAlgorithm::AlgorithmBase* algorithm = nullptr;

    void start();
    void animate();
    void showStep();
    void setState(State next);

    TerminalUI::WButton startButton{"START"};
    TerminalUI::WButton pauseButton{"Pause"};
    TerminalUI::WButton endButton{"End"};
    TerminalUI::WSpace buttonGap3{{2, 1}};
    TerminalUI::WSpace panelGapTop{{0, 1}};
    TerminalUI::Layout panelRow{true};
    TerminalUI::WSpace panelPadLeft{{2, 1}};
    TerminalUI::WColoredBar panel;
    TerminalUI::WSpace panelPadRight{{2, 1}};
    TerminalUI::WSpace panelGapBottom{{0, 1}};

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
