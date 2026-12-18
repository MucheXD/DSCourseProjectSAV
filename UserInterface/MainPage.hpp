#pragma once
#include "PageBody.hpp"
#include "PlayRouting.hpp"

class MainPage {
public:
    MainPage();
    TerminalUI::LogicComponent* getRoot() { return &root; }
    bool tick() { return pageMode == 2 ? routing.tick() : body.tick(); }

private:
    void refreshMode();
    TerminalUI::Layout root{false};

    TerminalUI::Layout headerRow{true};
    TerminalUI::WSpace headerPadLeft{{2, 1}};
    TerminalUI::WLabel title{"排序算法控制台演示"};
    TerminalUI::WSpace headerPadRight{{2, 1}};
    TerminalUI::WButton modeButton{"可视化模式"};

    PageBody body;
    PlayRouting routing;
    int pageMode = 0;
};
