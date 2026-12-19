#include "MainPage.hpp"

#include "Render/Renderer.hpp"

int main() {
    MainPage page;
    TerminalUI::Renderer renderer(page.getRoot());
    return renderer.run([&] {
        if (page.tick()) renderer.requestUpdate();
    });
}
