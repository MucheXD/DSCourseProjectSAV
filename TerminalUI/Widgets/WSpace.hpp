#pragma once

#include "WidgetBase.hpp"

namespace TerminalUI {

class WSpace : public WidgetBase {
public:
    WSpace(Size size = {0, 0}) { preferredSize = size; }
    AreaBuffer Render(Size size,
                      [[maybe_unused]] bool focused = false) override {
        return AreaBuffer(size);
    };
    void setPreferredSize(Size size) { preferredSize = size; };
    Size getPreferredSize() override { return preferredSize; }

private:
    Size preferredSize = {0, 0};
};

}  // namespace TerminalUI
