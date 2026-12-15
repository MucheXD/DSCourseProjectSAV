#include "VisualMode.hpp"

#include <iterator>
#include <random>

using TerminalUI::RenderStyle;
using Color = TerminalUI::RenderStyle::Color;
using Flag = TerminalUI::RenderStyle::Flag;

namespace {

using Mark = SortAlgorithm::SortContext::Mark;
Color markColor(Mark mark);

constexpr Flag noFlag = static_cast<Flag>(0);

RenderStyle textStyle(Color fg, bool bold = false) {
    return RenderStyle(fg, Color::Default, bold ? Flag::Bold : noFlag);
}

}  // namespace

VisualMode::VisualMode() : Layout(false) {
    panelRow.addChild(&panelPadLeft);
    panelRow.addChild(&panel, 1);
    panelRow.addChild(&panelPadRight);

    const struct {
        Mark mark;
        const char* text;
    } legend[] = {{Mark::None, "Normal"},   {Mark::Compare, "Compare"},
                  {Mark::Swap, "Swap"},     {Mark::Write, "Write"},
                  {Mark::Merge, "Merge"},   {Mark::Pivot, "Pivot"},
                  {Mark::Sorted, "Sorted"}};
    legendRow.addChild(&legendPadLeft);
    for (std::size_t i = 0; i < std::size(legend); ++i) {
        legendLabels[i].setText(legend[i].text);
        legendLabels[i].setStyle(textStyle(markColor(legend[i].mark), true));
        legendRow.addChild(&legendLabels[i], 1);
    }

    // 统计行：Comp、Swap、Write 之间由弹性空间撑开。
    compareLabel.setStyle(textStyle(Color::White, true));
    compareUnit.setStyle(textStyle(Color::White));
    swapLabel.setStyle(textStyle(Color::White, true));
    swapUnit.setStyle(textStyle(Color::White));
    writeLabel.setStyle(textStyle(Color::White, true));
    writeUnit.setStyle(textStyle(Color::White));

    // 标签、数值、单位紧挨着，富余宽度由各子组件均摊（文本默认左对齐）。
    compareGroup.addChild(&compareLabel);
    compareGroup.addChild(&compareValue);
    compareGroup.addChild(&compareUnit);
    swapGroup.addChild(&swapLabel);
    swapGroup.addChild(&swapValue);
    swapGroup.addChild(&swapUnit);
    writeGroup.addChild(&writeLabel);
    writeGroup.addChild(&writeValue);
    writeGroup.addChild(&writeUnit);

    statsRow.addChild(&statsPadLeft);
    statsRow.addChild(&compareGroup);
    statsRow.addSpacer();
    statsRow.addChild(&swapGroup);
    statsRow.addSpacer();
    statsRow.addChild(&writeGroup);
    statsRow.addChild(&statsPadRight);

    startButton.setColorTheme(Color::Green);
    prevButton.setColorTheme(Color::White);
    nextButton.setColorTheme(Color::White);
    pauseButton.setColorTheme(Color::White);
    endButton.setColorTheme(Color::Red);
    startButton.setOnClick([this] { start(); });
    speedButton.setOnClick([this] { animate(); });
    pauseButton.setOnClick([this] { pause(); });
    endButton.setOnClick([this] { setState(State::Idle); });
    prevButton.setOnClick([this] {
        --step;
        showStep();
    });
    nextButton.setOnClick([this] {
        ++step;
        showStep();
    });
    setState(State::Idle);
    addChild(&panelGapTop);
    addChild(&chartArea, 1);
    addChild(&statsGap);
    addChild(&statsRow);
    addChild(&buttonGapTop);
    addChild(&buttonRow);
    addChild(&bottomPad);
}

void VisualMode::start() {
    std::mt19937 engine(std::random_device{}());
    std::uniform_int_distribution<int> value(1, 40);
    std::vector<SortAlgorithm::SortElement> input;
    for (int i = 0; i < 15; ++i) input.emplace_back(value(engine));
    algorithm = algorithms[algorithmSelector.getIndex()];
    algorithm->setData(std::move(input));
    algorithm->run(true);
    step = 0;
    showStep();
    setState(State::Manual);
}

void VisualMode::setState(State next) {
    if ((state == State::Idle) != (next == State::Idle)) {
        chartArea.clearChildren();
        if (next != State::Idle) {
            chartArea.addChild(&panelRow, 1);
            chartArea.addChild(&panelGapBottom);
            chartArea.addChild(&legendRow);
        }
    }
    state = next;
    buttonRow.clearChildren();
    buttonRow.addChild(&buttonPadLeft);
    if (state == State::Idle) {
        if (algorithm) algorithm->setData({});
        algorithm = nullptr;
        panel.setData({}, {});
        compareValue.setValue(0);
        swapValue.setValue(0);
        writeValue.setValue(0);
        buttonRow.addChild(&startButton, 1);
        buttonRow.addChild(&buttonGap1);
        buttonRow.addChild(&algorithmSelector, 1);
    } else {
        if (state == State::Manual) {
            speedButton.setText("Animate");
            speedButton.setColorTheme(Color::White);
        }
        buttonRow.addChild(&speedButton, 3);
        buttonRow.addChild(&buttonGap1);
        if (state == State::Playing) {
            buttonRow.addChild(&pauseButton, 4);
        } else {
            buttonRow.addChild(&prevButton, 2);
            buttonRow.addChild(&buttonGap2);
            buttonRow.addChild(&nextButton, 2);
        }
        buttonRow.addChild(&buttonGap3);
        buttonRow.addChild(&endButton, 0);
    }
    buttonRow.addChild(&buttonPadRight);
}

void VisualMode::animate() {
    if (state == State::Playing) {
        speed = speed % 3 + 1;
    } else {
        speed = 1;
        setState(State::Playing);
    }
    speedButton.setText(std::to_string(speed) + "x Speed >");
    speedButton.setColorTheme(speed == 1   ? Color::Blue
                              : speed == 2 ? Color::Purple
                                           : Color::Green);
    deadline = Clock::now() + std::chrono::milliseconds(300 / speed);
}

void VisualMode::pause() {
    if (state == State::Playing) setState(State::Manual);
}

bool VisualMode::tick() {
    if (state != State::Playing || Clock::now() < deadline) return false;
    ++step;
    showStep();
    deadline = Clock::now() + std::chrono::milliseconds(500 / speed);
    return true;
}

namespace {

Color markColor(Mark mark) {
    switch (mark) {
        case Mark::None:
            return Color::Blue;
        case Mark::Compare:
            return Color::Yellow;
        case Mark::Swap:
            return Color::Red;
        case Mark::Write:
            return Color::Aqua;
        case Mark::Merge:
            return Color::White;
        case Mark::Pivot:
            return Color::Purple;
        case Mark::Sorted:
            return Color::Green;
    }
    throw std::logic_error("Unknown sort mark");
}

}  // namespace

void VisualMode::showStep() {
    const auto& context = algorithm->getContext();
    const auto& frame = context.atStep(step);
    std::vector<Color> colors;
    colors.reserve(frame.markedIndices.size());
    for (auto mark : frame.markedIndices) colors.push_back(markColor(mark));
    panel.setData(
        std::vector<int>(frame.snapshot.begin(), frame.snapshot.end()),
        std::move(colors));
    compareValue.setValue(frame.comparisons);
    swapValue.setValue(frame.swaps);
    writeValue.setValue(frame.writes);
    const bool finished = step + 1 == context.stepCount();
    prevButton.setDisabled(step == 0);
    nextButton.setDisabled(finished);
    speedButton.setDisabled(finished);
    if (finished) pause();
}
