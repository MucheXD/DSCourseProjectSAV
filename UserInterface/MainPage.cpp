#include "MainPage.hpp"
#include "Render/Renderer.hpp"
#include "ButtonStyle.hpp"

using Color = TerminalUI::RenderStyle::Color;

MainPage::MainPage() {
    title.setStyle({Color::Green, Color::Default, TerminalUI::RenderStyle::Flag::Bold});
    headerRow.addChild(&headerPadLeft);
    headerRow.addChild(&title, 1);
    headerRow.addChild(&headerPadRight);
    headerRow.addChild(&modeButton);

    root.addChild(&headerRow);
    root.addChild(&body, 1);
    modeButton.setOnClick([this] {
        body.toggle();
        refreshMode();
    });
    refreshMode();
}

void MainPage::refreshMode() {
    const bool visualize = body.isVisual();
    modeButton.setText(visualize ? "可视化模式" : "比较模式");
    styleButton(modeButton, visualize ? Color::Yellow : Color::Aqua);
}

int main() {
    MainPage page;
    TerminalUI::Renderer renderer(page.getRoot());
    return renderer.run([&] {
        if (page.tick()) renderer.requestUpdate();
    });
}
