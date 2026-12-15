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
        : label(std::move(text), {}, WLabel::Alignment::Center),
          onClick(std::move(onClick)) {}

    Size getPreferredSize() override {
        Size size = label.getPreferredSize();
        size.w += horizontalPadding * 2;
        return size;
    }

    AreaBuffer Render(Size size, bool focused = false) override {
        AreaBuffer buffer(size);
        if (size.w <= 0 || size.h <= 0) return buffer;

        const RenderStyle style = disabled  ? disabledStyle
                                  : focused ? focusedStyle
                                            : normalStyle;
        label.setStyle(style);

        const int padding =
            size.w >= horizontalPadding * 2 ? horizontalPadding : size.w / 2;
        const int labelWidth = size.w - padding * 2;
        RenderBlock background(" ", style);
        buffer.fill({0, 0}, size, background);
        if (labelWidth > 0)
            buffer.blit(label.Render({labelWidth, size.h}), {padding, 0});
        return buffer;
    }

    bool onEvent(Event event) override {
        if (!disabled && event == Event::Ctrl::Enter) {
            if (onClick) onClick();
            return true;
        }
        return false;
    }

    bool isFocusable() override { return !disabled; }
    void setDisabled(bool value) { disabled = value; }
    bool isDisabled() const { return disabled; }

    void setText(std::string text) { label.setText(std::move(text)); }
    const std::string& getText() const { return label.getText(); }
    void setOnClick(Callback callback) { onClick = std::move(callback); }

    // 文案默认居中，与视觉稿一致；需要左对齐时可显式指定。
    void setAlignment(WLabel::Alignment value) { label.setAlignment(value); }
    WLabel::Alignment getAlignment() const { return label.getAlignment(); }

    // 未聚焦/聚焦底色可配置，默认保持原有黑白/反色绿。
    void setStyles(RenderStyle normal, RenderStyle focused,
                   RenderStyle disabled = {RenderStyle::Color::Gray,
                                           RenderStyle::Color::Black}) {
        normalStyle = std::move(normal);
        focusedStyle = std::move(focused);
        disabledStyle = std::move(disabled);
    }
    void setColorTheme(RenderStyle::Color background) {
        setStyles({RenderStyle::Color::Black, background},
                  {RenderStyle::Color::Black, background,
                   RenderStyle::Flag::Bold | RenderStyle::Flag::Underline});
    }
    const RenderStyle& getNormalStyle() const { return normalStyle; }
    const RenderStyle& getFocusedStyle() const { return focusedStyle; }

private:
    static constexpr int horizontalPadding = 1;
    bool disabled = false;
    WLabel label;
    Callback onClick;
    RenderStyle normalStyle{RenderStyle::Color::Black,
                            RenderStyle::Color::White};
    RenderStyle focusedStyle{
        RenderStyle::Color::Black, RenderStyle::Color::Green,
        RenderStyle::Flag::Bold | RenderStyle::Flag::Underline};
    RenderStyle disabledStyle{RenderStyle::Color::Gray,
                              RenderStyle::Color::Black};
};

}  // namespace TerminalUI
