#pragma once

#include "../Compositor/LogicComponent.hpp"
#include "SystemInterface.hpp"

namespace TerminalUI {

class Renderer {
public:
    explicit Renderer(LogicComponent* root) : rootComponent(root) {}
    // Render one frame; event handling and scheduling belong to the caller.
    int run();

private:
    LogicComponent* rootComponent;
    bool updatePage();
    std::optional<AreaBuffer> lastFrame;
};
}  // namespace TerminalUI
