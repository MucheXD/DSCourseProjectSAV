#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../Render/AreaBuffer.hpp"
#include "../Render/RenderBlock.hpp"
#include "../Render/RenderStyle.hpp"
#include "WidgetBase.hpp"

namespace TerminalUI {

// 水平彩色条形图：每行左侧是数值，中间是 Y 轴竖线，右侧是相对长度着色的 Bar。
// 输入为等长的数值向量与颜色向量。
class WColoredBar : public WidgetBase {
public:
    using Color = RenderStyle::Color;

    WColoredBar() = default;

    WColoredBar(std::vector<int> values, std::vector<Color> colors) {
        setData(std::move(values), std::move(colors));
    }

    void setData(std::vector<int> newValues, std::vector<Color> newColors) {
        if (newValues.size() != newColors.size())
            throw std::invalid_argument(
                "WColoredBar values and colors must have the same size");
        values = std::move(newValues);
        colors = std::move(newColors);
    }

    const std::vector<int>& getValues() const { return values; }
    const std::vector<Color>& getColors() const { return colors; }

    // 横向期望大小由数值极差决定，纵向期望大小由元素个数决定。
    Size getPreferredSize() override {
        if (values.empty()) return {0, 0};
        const auto [minIt, maxIt] = std::minmax_element(values.begin(),
                                                        values.end());
        const auto range = static_cast<long long>(*maxIt) - *minIt;
        return {static_cast<int>(std::clamp<long long>(
                    range, 1, std::numeric_limits<int>::max())),
                static_cast<int>(values.size())};
    }

    AreaBuffer Render(Size size,
                      [[maybe_unused]] bool focused = false) override {
        if (size.w <= 0 || size.h <= 0 || values.empty())
            return AreaBuffer(size);

        const auto [minIt, maxIt] = std::minmax_element(values.begin(),
                                                        values.end());
        const int minValue = *minIt;
        const int maxValue = *maxIt;
        const long long range =
            static_cast<long long>(maxValue) - static_cast<long long>(minValue);

        // 数值区宽度按最长数字对齐；空间不足时优先保留 Y 轴与 Bar。
        int desiredValueWidth = 0;
        for (int value : values)
            desiredValueWidth = std::max(
                desiredValueWidth,
                static_cast<int>(std::to_string(value).size()));
        const int axisWidth = size.w > 0 ? 1 : 0;
        const int valueWidth =
            std::min(desiredValueWidth, std::max(0, size.w - axisWidth - 1));
        const int barWidth = size.w - valueWidth - axisWidth;

        const int count = static_cast<int>(values.size());
        const int top = size.h > count ? (size.h - count) / 2 : 0;
        const int visibleCount = std::min(count, size.h);

        AreaBuffer result(Size{size.w, 0});
        for (int y = 0; y < size.h; ++y) {
            const int index = y - top;
            if (index < 0 || index >= visibleCount) {
                result.append(AreaBuffer(Size{size.w, 1}), false);
                continue;
            }

            const int value = values[static_cast<size_t>(index)];

            AreaBuffer valuePart(Size{valueWidth, 1});
            if (valueWidth > 0) {
                const std::string text = std::to_string(value);
                const int padding =
                    std::max(0, valueWidth - static_cast<int>(text.size()));
                RenderBlock valueBlock(
                    std::string(static_cast<size_t>(padding), ' ') + text);
                if (valueBlock.getWidth() > valueWidth)
                    valueBlock.takeRight(valueWidth);
                valuePart.setBlock({0, 0}, valueBlock);
            }

            AreaBuffer axisPart(Size{axisWidth, 1});
            if (axisWidth > 0)
                axisPart.setBlock(
                    {0, 0},
                    RenderBlock("│", RenderStyle(Color::Gray, Color::Default)));

            AreaBuffer barPart(Size{barWidth, 1});
            if (barWidth > 0) {
                double ratio = 1.0;
                if (range > 0)
                    ratio = static_cast<double>(
                                static_cast<long long>(value) -
                                static_cast<long long>(minValue)) /
                            static_cast<double>(range);
                const int barLength = std::clamp(
                    static_cast<int>(std::lround(ratio * barWidth)), 1,
                    barWidth);
                if (barLength > 0) {
                    RenderBlock bar;
                    bar.setSpace(barLength);
                    bar.setStyle(RenderStyle(
                        Color::Default, colors[static_cast<size_t>(index)]));
                    barPart.setBlock({0, 0}, bar);
                }
            }

            AreaBuffer row(Size{0, 1});
            row.append(valuePart, true);
            row.append(axisPart, true);
            row.append(barPart, true);
            result.append(row, false);
        }
        return result;
    }

private:
    std::vector<int> values;
    std::vector<Color> colors;
};

}  // namespace TerminalUI
