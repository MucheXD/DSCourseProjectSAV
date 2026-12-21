#pragma once
#include <algorithm>

#include "WLabel.hpp"

namespace TerminalUI {
class WProgress : public WidgetBase {
public:
    void setProgress(std::size_t done, std::size_t total) {
        done = std::min(done, total);
        fraction = total ? static_cast<double>(done) / total : 0;
        label.setText(std::to_string(done) + " / " + std::to_string(total));
    }
    Size getPreferredSize() override { return label.getPreferredSize(); }
    AreaBuffer Render(Size size, bool = false) override {
        AreaBuffer result(size);
        if (result.isZeroSize()) return result;
        const int split = static_cast<int>(fraction * size.w);
        // 两段共享同一居中文本，分界线可以穿过数字。
        for (int x = 0; x < size.w;) {
            const bool filled = x < split;
            const int width = (filled ? split : size.w) - x;
            RenderStyle style(Color::Black,
                              filled ? Color::Green : Color::White,
                              RenderStyle::Flag::Bold);
            result.fill({x, 0}, {width, size.h}, RenderBlock(" ", style));
            label.setStyle(style);
            auto line = label.Render({size.w, 1});
            AreaBuffer part({width, 1});
            part.blit(line, {-x, 0});
            result.blit(part, {x, size.h / 2});
            x += width;
        }
        return result;
    }

private:
    using Color = RenderStyle::Color;
    double fraction = 0;
    WLabel label{"0 / 0", {}, WLabel::Alignment::Center};
};
}  // namespace TerminalUI
