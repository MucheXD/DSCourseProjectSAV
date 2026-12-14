#include "Render/AreaBuffer.hpp"

using namespace TerminalUI;

int main() {
    AreaBuffer previous({16, 1});
    previous.setBlock({2, 0}, RenderBlock("Prev"));
    previous.setBlock({9, 0}, RenderBlock("Next"));
    const AreaBuffer blank({16, 1});
    const auto diff = blank - previous;
    const auto output = blank.Render(diff);
    if (output.find("\033[1;3H\033[0m    ") == std::string::npos) return 1;
    if (output.find("\033[1;10H\033[0m    ") == std::string::npos) return 2;
    return 0;
}
