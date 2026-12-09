#include "Renderer.hpp"
#include "RenderTiming.hpp"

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
    const bool timingEnabled = Timing::begin();
    Size terminalSize;
    const bool full = !lastFrame;
    bool success;
    {
    Timing::Scope frameTiming(Timing::Frame);
    {
        Timing::Scope timing(Timing::TerminalSize);
        terminalSize = getTerminalSize();
    }
    AreaBuffer currentFrame = [&] {
        Timing::Scope timing(Timing::Compose);
        return rootComponent->Render(terminalSize);
    }();
    if (currentFrame.getSize() != terminalSize)
        throw std::logic_error(
            "root component returned an incorrect frame size");
    std::vector<bool> diff;
    {
        Timing::Scope timing(Timing::Diff);
        if (lastFrame) diff = currentFrame - *lastFrame;
        else diff.assign(static_cast<size_t>(terminalSize.w) * terminalSize.h, true);
    }
    std::string encoded;
    {
        Timing::Scope timing(Timing::Encode);
        encoded = currentFrame.Render(diff);
    }
    {
        Timing::Scope timing(Timing::Write);
        if (!lastFrame || lastFrame->getSize() != currentFrame.getSize())
            std::cout << "\033[2J";
        std::cout << "\033[1;1H" << encoded;
    }
    {
        Timing::Scope timing(Timing::Flush);
        std::cout.flush();
    }
    success = static_cast<bool>(std::cout);
    if (success) {
        Timing::Scope timing(Timing::Save);
        lastFrame = std::move(currentFrame);
    }
    }
    if (timingEnabled) Timing::finish(terminalSize.w, terminalSize.h, full);
    return success;
}
}  // namespace TerminalUI
