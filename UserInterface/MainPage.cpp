#include <cstdlib>
#include <ctime>
#include <iostream>

#include "Compositor/Layout.hpp"
#include "Render/Renderer.hpp"
#include "Widgets/WDebug.hpp"

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    TerminalUI::Layout root;
    root.addChild(new TerminalUI::WDebug({8, 1}), 1);
    root.addChild(new TerminalUI::WDebug({1, 1}), 2);

    TerminalUI::Renderer renderer(&root);
    renderer.run();

    return 0;
}
