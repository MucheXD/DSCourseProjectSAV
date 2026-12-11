#pragma once

#include <functional>
#include <string>
#include <utility>

#include "WLabel.hpp"

namespace TerminalUI {

class WButton : public WidgetBase {
public:
    using Callback = std::function<void()>;

    explicit WButton(std::string text, Callback onClick = {})
        : label(std::move(text)), onClick(std::move(onClick)) {}

    Size getPreferredSize() override {
        Size size = label.getPreferredSize();
        size.w += horizontalPadding * 2;
        return size;
    }

    AreaBuffer Render(Size size, bool focused = false) override {
        AreaBuffer buffer(size);
        if (size.w <= 0 || size.h <= 0) return buffer;

        const RenderStyle style = focused ? focusedStyle : normalStyle;
        label.setStyle(style);

        const int padding = size.w >= horizontalPadding * 2
                                ? horizontalPadding
                                : size.w / 2;
        const int labelWidth = size.w - padding * 2;
        RenderBlock background(" ", style);
        buffer.fill({0, 0}, size, background);
        if (labelWidth > 0)
            buffer.blit(label.Render({labelWidth, size.h}), {padding, 0});
        return buffer;
    }

    bool onEvent(Event event) override {
        if (event == Event::Key::Enter) {
            if (onClick) onClick();
            return true;
        }
        return false;
    }

    bool isFocusable() override { return true; }

    void setText(std::string text) { label.setText(std::move(text)); }
    const std::string& getText() const { return label.getText(); }
    void setOnClick(Callback callback) { onClick = std::move(callback); }

private:
    static constexpr int horizontalPadding = 1;
    inline static const RenderStyle normalStyle{RenderStyle::Color::Black,
                                                RenderStyle::Color::White};
    inline static const RenderStyle focusedStyle{RenderStyle::Color::White,
                                                 RenderStyle::Color::Green};

    WLabel label;
    Callback onClick;
};

}  // namespace TerminalUI
