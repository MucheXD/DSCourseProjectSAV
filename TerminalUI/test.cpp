#include "Render/AreaBuffer.hpp"
#include "Widgets/WSelector.hpp"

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
    WSelector selector{{"A", "Longer", "C"}};
    const Event enter{Event::Type::Control, 'J'};
    const Event left{Event::Type::Arrow, static_cast<char>(Event::Arrow::Left)};
    const Event right{Event::Type::Arrow,
                      static_cast<char>(Event::Arrow::Right)};
    if (!selector.isFocusable() || selector.onEvent(left)) return 3;
    if (!selector.onEvent(enter) || !selector.onEvent(left) ||
        selector.getIndex() != 2)
        return 4;
    if (!selector.onEvent(right) || selector.getIndex() != 0) return 5;
    if (selector.onEvent({Event::Type::Raw, 'x'}) || selector.onEvent(right))
        return 6;
    if (!selector.onEvent(enter) || !selector.onEvent(enter) ||
        selector.onEvent(left))
        return 7;
    return 0;
}
