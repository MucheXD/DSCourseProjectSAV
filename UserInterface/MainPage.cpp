#include "MainPage.hpp"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "Render/Renderer.hpp"

using TerminalUI::RenderStyle;
using Color = TerminalUI::RenderStyle::Color;
using Flag = TerminalUI::RenderStyle::Flag;

namespace {

constexpr Flag noFlag = static_cast<Flag>(0);

// 按钮的常态/聚焦态。聚焦态保留底色（配色表达状态，不能被焦点冲掉），
// 只加下划线作为光标提示。
std::pair<RenderStyle, RenderStyle> buttonStyles(Color fg, Color bg) {
    return {RenderStyle(fg, bg, Flag::Bold),
            RenderStyle(fg, bg, Flag::Bold | Flag::Underline)};
}

RenderStyle textStyle(Color fg, bool bold = false) {
    return RenderStyle(fg, Color::Default, bold ? Flag::Bold : noFlag);
}

}  // namespace

MainPage::MainPage() {
    // 标题行：标题左对齐并吃掉富余宽度，把模式按钮推到右侧。
    title.setStyle(textStyle(Color::Green, true));
    headerRow.addChild(&headerPadLeft);
    headerRow.addChild(&title, 1);
    headerRow.addChild(&headerPadRight);
    headerRow.addChild(&modeButton);

    // 可视化面板：水平彩色条形图，横向留出边距。
    panel.setData({48, 12, 76, 33, 91, 25, 60, 8, 84, 57},
                  {Color::Blue, Color::Aqua, Color::Green, Color::Yellow,
                   Color::Red, Color::Purple, Color::Blue, Color::Gray,
                   Color::Green, Color::Yellow});
    panelRow.addChild(&panelPadLeft);
    panelRow.addChild(&panel, 1);
    panelRow.addChild(&panelPadRight);

    // 统计行：左侧 Comp、右侧 Swap，中间由弹性空间撑开。
    compareLabel.setStyle(textStyle(Color::White, true));
    compareValue.setStyle(textStyle(Color::Gray, true));
    compareUnit.setStyle(textStyle(Color::White));
    swapLabel.setStyle(textStyle(Color::White, true));
    swapValue.setStyle(textStyle(Color::Gray, true));
    swapUnit.setStyle(textStyle(Color::White));

    // 标签、数值、单位紧挨着，富余宽度由各子组件均摊（文本默认左对齐）。
    compareGroup.addChild(&compareLabel);
    compareGroup.addChild(&compareValue);
    compareGroup.addChild(&compareUnit);
    swapGroup.addChild(&swapLabel);
    swapGroup.addChild(&swapValue);
    swapGroup.addChild(&swapUnit);

    statsRow.addChild(&statsPadLeft);
    statsRow.addChild(&compareGroup);
    statsRow.addSpacer();
    statsRow.addChild(&swapGroup);
    statsRow.addChild(&statsPadRight);

    // 按钮行：速度按钮占大头，Prev/Next 均分剩余宽度。
    buttonRow.addChild(&buttonPadLeft);
    buttonRow.addChild(&speedButton, 3);
    buttonRow.addChild(&buttonGap1);
    buttonRow.addChild(&prevButton, 2);
    buttonRow.addChild(&buttonGap2);
    buttonRow.addChild(&nextButton, 2);
    buttonRow.addChild(&buttonPadRight);

    const auto stepperStyles = buttonStyles(Color::Black, Color::White);
    prevButton.setStyles(stepperStyles.first, stepperStyles.second);
    nextButton.setStyles(stepperStyles.first, stepperStyles.second);

    modeButton.setOnClick([this] { toggleMode(); });
    speedButton.setOnClick([this] { cycleSpeed(); });
    prevButton.setOnClick([this] { stepBackward(); });
    nextButton.setOnClick([this] { stepForward(); });

    // 纵向顺序即视觉顺序；只有面板行带权重，多余高度全部给可视化区。
    root.addChild(&headerRow);
    root.addChild(&panelGapTop);
    root.addChild(&panelRow, 1);
    root.addChild(&panelGapBottom);
    root.addChild(&statsGap);
    root.addChild(&statsRow);
    root.addChild(&buttonGapTop);
    root.addChild(&buttonRow);
    root.addChild(&bottomPad);

    refreshMode();
    refreshSpeed();
    refreshCounters();
}

void MainPage::toggleMode() {
    mode = mode == Mode::Visualize ? Mode::Compare : Mode::Visualize;
    refreshMode();
}

void MainPage::cycleSpeed() {
    speed = speed >= speedMax ? speedMin : speed + 1;
    refreshSpeed();
}

void MainPage::stepForward() {
    step = std::min(step + 1, maxStep);
}

void MainPage::stepBackward() {
    step = std::max(step - 1, 0);
}

void MainPage::refreshMode() {
    const bool visualize = mode == Mode::Visualize;
    modeButton.setText(visualize ? "可视化模式" : "比较模式");
    const auto styles =
        buttonStyles(Color::Black, visualize ? Color::Yellow : Color::Aqua);
    modeButton.setStyles(styles.first, styles.second);
}

void MainPage::refreshSpeed() {
    // 文案带速度档位箭头，颜色随档位变化：1x 蓝 / 2x 紫 / 3x 绿。
    std::string text = std::to_string(speed) + "x Speed ";
    text.append(static_cast<size_t>(speed), '>');
    speedButton.setText(text);

    const Color background = speed == 1   ? Color::Blue
                             : speed == 2 ? Color::Purple
                                          : Color::Green;
    const auto styles = buttonStyles(Color::Black, background);
    speedButton.setStyles(styles.first, styles.second);
}

void MainPage::refreshCounters() {
    compareValue.setText(formatCounter(comparisons));
    swapValue.setText(formatCounter(swaps));
}

std::string MainPage::formatCounter(int value) {
    const int clamped = std::clamp(value, 0, maxStep);
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%03d %03d", clamped / 1000,
                  clamped % 1000);
    return buffer;
}

int main() {
    MainPage page;
    TerminalUI::Renderer renderer(page.getRoot());
    return renderer.run();
}
