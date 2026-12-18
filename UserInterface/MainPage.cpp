#include "MainPage.hpp"

#include "Render/Renderer.hpp"

using Color = TerminalUI::RenderStyle::Color;

MainPage::MainPage() {
    title.setStyle(
        {Color::Green, Color::Default, TerminalUI::RenderStyle::Flag::Bold});
    headerRow.addChild(&headerPadLeft);
    headerRow.addChild(&title, 1);
    headerRow.addChild(&headerPadRight);
    headerRow.addChild(&modeButton);

    root.addChild(&headerRow);
    root.addChild(&body, 1);
    modeButton.setOnClick([this] {
        if (pageMode == 0) {
            pageMode = 1;
            body.toggle();
        } else if (pageMode == 1) {
            body.stop();
            pageMode = 2;
        } else {
            routing.stop();
            pageMode = 0;
            if (!body.isVisual()) body.toggle();
        }
        root.clearChildren();
        root.addChild(&headerRow);
        root.addChild(pageMode == 2 ? static_cast<TerminalUI::LogicComponent*>(&routing)
                                    : static_cast<TerminalUI::LogicComponent*>(&body), 1);
        refreshMode();
    });
    refreshMode();
}

void MainPage::refreshMode() {
    constexpr const char* labels[] = {"可视化模式", "比较模式", "路由演示"};
    constexpr Color colors[] = {Color::Yellow, Color::Aqua, Color::Green};
    modeButton.setText(labels[pageMode]);
    modeButton.setColorTheme(colors[pageMode]);
}

int main() {
    MainPage page;
    TerminalUI::Renderer renderer(page.getRoot());
    return renderer.run([&] {
        if (page.tick()) renderer.requestUpdate();
    });
}
