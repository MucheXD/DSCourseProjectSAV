#include <cstdlib>
#include <ctime>
#include <iostream>

#include "Render/Renderer.hpp"
#include "Widgets/Layout.hpp"
#include "Widgets/WDebug.hpp"

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    TerminalUI::Layout root;
    TerminalUI::Layout* v = new TerminalUI::Layout(false);
    root.addChild(v);
    v->addChild(new TerminalUI::WDebug({8, 1}), 1);
    v->addChild(new TerminalUI::WDebug({1, 1}), 2);
    root.addChild(new TerminalUI::WDebug({1, 1}));

    TerminalUI::Renderer renderer(&root);
    renderer.run();

    return 0;
}
