#pragma once

#include <string>
#include <utility>

#include "../Render/RenderStyle.hpp"
#include "WidgetBase.hpp"

namespace TerminalUI {

class WLabel : public WidgetBase {
public:
    enum class Alignment { Left, Center, Right };

    explicit WLabel(std::string text = {}, RenderStyle style = {},
                    Alignment alignment = Alignment::Left)
        : text(std::move(text)),
          style(std::move(style)),
          alignment(alignment) {}

    Size getPreferredSize() override {
        return {RenderBlock(text).getWidth(), 1};
    }

    AreaBuffer Render(Size size,
                      [[maybe_unused]] bool focused = false) override {
        AreaBuffer buffer(size);
        if (size.w <= 0 || size.h <= 0) return buffer;

        RenderBlock block(text, style);
        const int textWidth = block.getWidth();
        if (textWidth > size.w) {
            block.takeLeft(size.w, true);
        } else {
            const int padding = size.w - textWidth;
            const size_t leftPadding = alignment == Alignment::Center
                                           ? padding / 2
                                       : alignment == Alignment::Right ? padding
                                                                       : 0;
            const size_t rightPadding = padding - leftPadding;
            block.setText(std::string(leftPadding, ' ') + text +
                          std::string(rightPadding, ' '));
        }
        buffer.setBlock({0, size.h / 2}, block);
        return buffer;
    }

    void setText(std::string value) { text = std::move(value); }
    const std::string& getText() const { return text; }
    void setStyle(const RenderStyle& value) { style = value; }
    const RenderStyle& getStyle() const { return style; }
    void setAlignment(Alignment value) { alignment = value; }
    Alignment getAlignment() const { return alignment; }

private:
    std::string text;
    RenderStyle style;
    Alignment alignment;
};

}  // namespace TerminalUI