#pragma once

#include <algorithm>
#include <cstdint>
#include <string>

#include "WidgetBase.hpp"

namespace TerminalUI {
class WCounter : public WidgetBase {
public:
    explicit WCounter(std::uint64_t value = 0, unsigned digits = 6)
        : digits(digits) {
        setValue(value);
    }

    void setValue(std::uint64_t value) {
        number = std::to_string(value);
        format();
    }
    void setDigits(unsigned count) {
        digits = count;
        format();
    }
    Size getPreferredSize() override {
        return {static_cast<int>(padding.size() + significant.size()), 1};
    }
    AreaBuffer Render(Size size, bool = false) override {
        AreaBuffer result(size);
        if (result.isZeroSize()) return result;
        using Color = RenderStyle::Color;
        if (!padding.empty())
            result.setBlock({0, 0},
                            RenderBlock(padding, RenderStyle(Color::Gray)));
        const int x = static_cast<int>(padding.size());
        if (x < size.w)
            result.setBlock(
                {x, 0}, RenderBlock(significant, RenderStyle(Color::White)));
        return result;
    }

private:
    unsigned digits;
    std::string number, padding, significant;

    void format() {
        padding.clear();
        significant.clear();
        const auto width = std::max<std::size_t>(digits, number.size());
        for (auto remaining = width; remaining > 0; --remaining) {
            const bool pad = remaining > number.size();
            auto& part = pad ? padding : significant;
            if (remaining != width && remaining % 3 == 0) part += ' ';
            part += pad ? '0' : number[number.size() - remaining];
        }
    }
};
}  // namespace TerminalUI
