#pragma once
#include "RankMode.hpp"
#include "VisualMode.hpp"

class PageBody : public TerminalUI::Layout {
public:
    PageBody() { addChild(&visual, 1); }
    bool isVisual() const { return showingVisual; }
    bool tick() { return showingVisual ? visual.tick() : rank.tick(); }
    void stop() {
        if (showingVisual)
            visual.pause();
        else
            rank.stop();
    }

    void toggle() {
        if (showingVisual)
            visual.pause();
        else
            rank.stop();
        showingVisual = !showingVisual;
        clearChildren();
        if (showingVisual)
            addChild(&visual, 1);
        else
            addChild(&rank, 1);
    }

private:
    bool showingVisual = true;
    VisualMode visual;
    RankMode rank;
};
