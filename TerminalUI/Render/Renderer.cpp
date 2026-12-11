#include "Renderer.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace TerminalUI {

int Renderer::run() {
    if (!rootComponent || !updatePage()) return 1;

    Size lastTerminalSize = getTerminalSize();
    int frameIdx = 0;
    while (true) {
        const auto event = waitKey(std::chrono::milliseconds(10));
        if (event) rootComponent->onEvent(*event);

        const Size terminalSize = getTerminalSize();
        if ((!event && terminalSize == lastTerminalSize)) continue;
        if (!updatePage()) return 1;
        lastTerminalSize = terminalSize;
        ++frameIdx;
        std::cout << "\033[1;1H" << frameIdx;
        std::cout.flush();
    }
}

bool Renderer::updatePage() {
    if (!rootComponent) return false;
    const Size terminalSize = getTerminalSize();
    AreaBuffer currentFrame = rootComponent->Render(terminalSize, true);
    if (currentFrame.getSize() != terminalSize)
        throw std::logic_error(
            "root component returned an incorrect frame size");
    if (!lastFrame) {
        std::cout << "\033[2J"
                  << "\033[1;1H"
                  << currentFrame.Render(std::vector<bool>(
                         static_cast<size_t>(terminalSize.w) * terminalSize.h,
                         true));
    } else {
        const auto diff = currentFrame - *lastFrame;
        if (lastFrame->getSize() != currentFrame.getSize())
            std::cout << "\033[2J";
        std::cout << "\033[1;1H";
        std::cout << currentFrame.Render(diff);
    }
    std::cout.flush();
    if (!std::cout) return false;
    lastFrame = std::move(currentFrame);
    return true;
}
}  // namespace TerminalUI
