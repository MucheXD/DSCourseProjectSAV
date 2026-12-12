#pragma once

#include <string>

#include "Widgets/Layout.hpp"
#include "Widgets/WButton.hpp"
#include "Widgets/WLabel.hpp"
#include "Widgets/WPanel.hpp"
#include "Widgets/WSpace.hpp"

// 排序算法控制台演示页。
// 页面自己持有全部状态，组件只负责展示；交互回调先改状态，再刷新文案与配色。
class MainPage {
public:
    MainPage();

    TerminalUI::LogicComponent* getRoot() { return &root; }

private:
    enum class Mode { Visualize, Compare };

    static constexpr int speedMin = 1;
    static constexpr int speedMax = 3;
    static constexpr int maxStep = 999999;

    void toggleMode();
    void cycleSpeed();
    void stepForward();
    void stepBackward();

    void refreshMode();
    void refreshSpeed();
    void refreshStep();
    void refreshCounters();

    // 6 位定宽计数，三三分组：1234 -> "001 234"
    static std::string formatCounter(int value);

    // 状态
    Mode mode = Mode::Visualize;
    int speed = speedMin;
    int step = 0;
    int comparisons = 0;
    int swaps = 0;

    // 组件
    TerminalUI::Layout root{false};

    TerminalUI::Layout headerRow{true};
    TerminalUI::WSpace headerPadLeft{{2, 1}};
    TerminalUI::WLabel title{"排序算法控制台演示"};
    TerminalUI::WSpace headerPadRight{{2, 1}};
    TerminalUI::WButton modeButton{"可视化模式"};

    TerminalUI::WSpace panelGapTop{{0, 1}};
    TerminalUI::Layout panelRow{true};
    TerminalUI::WSpace panelPadLeft{{2, 1}};
    TerminalUI::WPanel panel{{0, 5}};
    TerminalUI::WSpace panelPadRight{{2, 1}};
    TerminalUI::WSpace panelGapBottom{{0, 1}};

    TerminalUI::WSpace statsGap{{0, 1}};
    TerminalUI::Layout statsRow{true};
    TerminalUI::WSpace statsPadLeft{{2, 1}};
    TerminalUI::Layout compareGroup{true};
    TerminalUI::WLabel compareLabel{"Comp： "};
    TerminalUI::WLabel compareValue{"000 000"};
    TerminalUI::WLabel compareUnit{" 次"};
    TerminalUI::Layout swapGroup{true};
    TerminalUI::WLabel swapLabel{"Swap： "};
    TerminalUI::WLabel swapValue{"000 000"};
    TerminalUI::WLabel swapUnit{" 次"};
    TerminalUI::WSpace statsPadRight{{2, 1}};

    TerminalUI::WSpace buttonGapTop{{0, 1}};
    TerminalUI::Layout buttonRow{true};
    TerminalUI::WSpace buttonPadLeft{{2, 1}};
    TerminalUI::WButton speedButton{"1x Speed >"};
    TerminalUI::WSpace buttonGap1{{2, 1}};
    TerminalUI::WButton prevButton{"Prev"};
    TerminalUI::WSpace buttonGap2{{2, 1}};
    TerminalUI::WButton nextButton{"Next"};
    TerminalUI::WSpace buttonPadRight{{2, 1}};

    TerminalUI::WSpace bottomPad{{0, 1}};
};
