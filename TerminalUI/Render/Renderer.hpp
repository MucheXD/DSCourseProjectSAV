#pragma once

#include <atomic>
#include <functional>

#include "./Render/LogicComponent.hpp"
#include "SystemInterface.hpp"

namespace TerminalUI {

class Renderer {
public:
    explicit Renderer(LogicComponent* root) : rootComponent(root) {}
    void requestUpdate() { dirty.store(true); }
    int run(std::function<void()> tick = {});

private:
    std::atomic_bool dirty{false};
    LogicComponent* rootComponent;
    bool updatePage();
    std::optional<AreaBuffer> lastFrame;
};
}  // namespace TerminalUI
