#pragma once

#include <string>
#include <utility>

#include "../Render/RenderBlock.hpp"
#include "../Render/RenderStyle.hpp"
#include "WidgetBase.hpp"

namespace TerminalUI {

// 纯色背景的区域，中心显示一行文本。用于可视化区一类的展示面板。
class WPanel : public WidgetBase {
public:
    explicit WPanel(Size preferred = {0, 0}) : preferredSize(preferred) {}

    Size getPreferredSize() override { return preferredSize; }
    void setPreferredSize(Size size) { preferredSize = size; }

    AreaBuffer Render(Size size,
                      [[maybe_unused]] bool focused = false) override {
        AreaBuffer buffer(size);
        if (size.w <= 0 || size.h <= 0) return buffer;
        buffer.fill({0, 0}, size, RenderBlock(" ", background));
        if (text.empty()) return buffer;

        RenderBlock block(text, textStyle);
        if (block.getWidth() > size.w) block.takeLeft(size.w, true);
        // 水平、垂直都居中：整块面板只有这一行内容。
        buffer.setBlock({(size.w - block.getWidth()) / 2, size.h / 2},
                        block);
        return buffer;
    }

    void setText(std::string value) { text = std::move(value); }
    const std::string& getText() const { return text; }
    void setBackground(RenderStyle value) { background = std::move(value); }
    void setTextStyle(RenderStyle value) { textStyle = std::move(value); }

private:
    Size preferredSize = {0, 0};
    std::string text;
    RenderStyle background{RenderStyle::Color::Gray,
                           RenderStyle::Color::Gray};
    RenderStyle textStyle{RenderStyle::Color::White,
                          RenderStyle::Color::Gray, RenderStyle::Flag::Bold};
};

}  // namespace TerminalUI
