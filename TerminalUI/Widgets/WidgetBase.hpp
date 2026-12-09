#pragma once

#include "../Compositor/LogicComponent.hpp"
#include "../Render/AreaBuffer.hpp"
#include "../Render/Types.hpp"

namespace TerminalUI {

class WidgetBase : public LogicComponent {
public:
    virtual AreaBuffer Render(Size size,
                              [[maybe_unused]] bool focused = false) = 0;
    virtual Size getPreferredSize() { return Size{0, 0}; };
    virtual bool onEvent([[maybe_unused]] Event e) { return false; }
};

}  // namespace TerminalUI