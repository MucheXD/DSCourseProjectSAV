
#pragma once

#include <cstdlib>

#include "../Render/AreaBuffer.hpp"
#include "../Render/RenderBlock.hpp"
#include "../Render/RenderStyle.hpp"
#include "WidgetBase.hpp"

namespace TerminalUI {

// Debug Widget 允许手动设定期望大小，整块填充同一种随机颜色
class WDebug : public WidgetBase {
public:
    WDebug(Size size = {1, 1}) { preferredSize = size; }

    AreaBuffer Render(Size size, bool focused = false) override {
        AreaBuffer buf = AreaBuffer(size);
        RenderStyle style = randomStyle(focused);
        buf.fill({0, 0}, size, RenderBlock("E", style));
        buf.fill({0, 0}, preferredSize, RenderBlock("D", style));
        return buf;
    }
    void setPreferredSize(Size size) { preferredSize = size; };
    Size getPreferredSize() override { return preferredSize; }
    bool isFocusable() override { return true; };

private:
    Size preferredSize = {1, 1};

    // 亮色前景 + 暗色背景的随机真彩色，保证字符可读
    static RenderStyle randomStyle(bool inv = false) {
        auto randWithin = [](int lo, int hi) {
            return lo + std::rand() % (hi - lo + 1);
        };
        int fg = (randWithin(192, 255) << 16) | (randWithin(192, 255) << 8) |
                 randWithin(192, 255);
        int bg = (randWithin(0, 64) << 16) | (randWithin(0, 64) << 8) |
                 randWithin(0, 64);
        if (inv) std::swap(fg, bg);
        return RenderStyle(fg, bg);
    }
};

}  // namespace TerminalUI