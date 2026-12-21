#pragma once

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "WLabel.hpp"

namespace TerminalUI {

class WSelector : public WidgetBase {
public:
    explicit WSelector(std::vector<std::string> options,
                       std::size_t initial = 0)
        : options(std::move(options)), index(initial) {
        if (this->options.empty())
            throw std::invalid_argument(
                "WSelector requires at least one option");
        label.setText(this->options.at(index));
    }

    bool isFocusable() override { return enabled; }
    std::size_t getIndex() const { return index; }
    void setDisabled(bool value) { enabled = !value; }
    void setOptions(std::vector<std::string> values) {
        if (values.empty())
            throw std::invalid_argument(
                "WSelector requires at least one option");
        options = std::move(values);
        index = 0;
        selected = false;
        label.setText(options.front());
    }

    bool onEvent(Event event) override {
        if (!enabled) return false;
        if (event == Event::Ctrl::Enter) {
            selected = !selected;
            return true;
        }
        if (!selected) return false;
        if (event == Event::Arrow::Left) {
            index = index == 0 ? options.size() - 1 : index - 1;
        } else if (event == Event::Arrow::Right) {
            index = (index + 1) % options.size();
        } else {
            selected = false;
            return false;
        }
        label.setText(options[index]);
        return true;
    }

    Size getPreferredSize() override {
        int width = 0;
        for (const auto& option : options)
            width = std::max(width, RenderBlock(option).getWidth());
        return {width + 2 * inset, 1};
    }

    AreaBuffer Render(Size size, bool focused = false) override {
        using Color = RenderStyle::Color;
        using Flag = RenderStyle::Flag;
        AreaBuffer buffer(size);
        if (size.w <= 0 || size.h <= 0) return buffer;
        RenderStyle style(
            enabled ? Color::Black : Color::Gray,
            enabled ? (selected ? Color::Green : Color::White) : Color::Black);
        if (focused) style.flags = Flag::Bold | Flag::Underline;
        buffer.fill({0, 0}, size, RenderBlock(" ", style));
        int margin = 0;
        if (size.w >= 2 * inset) {
            margin = inset;
            buffer.setBlock({1, size.h / 2}, RenderBlock("◀", style));
            buffer.setBlock({size.w - inset, size.h / 2},
                            RenderBlock("▶", style));
        }
        label.setStyle(style);
        if (size.w > 2 * margin)
            buffer.blit(label.Render({size.w - 2 * margin, 1}),
                        {margin, size.h / 2});
        return buffer;
    }

private:
    const int inset = 1 + RenderBlock("◀").getWidth();
    std::vector<std::string> options;
    std::size_t index = 0;
    bool selected = false;
    bool enabled = true;
    WLabel label{"", {}, WLabel::Alignment::Center};
};

}  // namespace TerminalUI
