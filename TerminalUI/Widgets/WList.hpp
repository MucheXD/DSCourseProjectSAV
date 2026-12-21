#pragma once
#include <deque>

#include "Layout.hpp"
#include "WButton.hpp"

namespace TerminalUI {
class WList : public Layout {
public:
    WList() : Layout(false) { addChild(&header); }
    WButton& getHeader() { return header; }
    WLabel& at(std::size_t index) { return labels.at(index); }
    WLabel& append(std::string text = {}) {
        auto& label = labels.emplace_back(std::move(text), RenderStyle{},
                                          WLabel::Alignment::Center);
        addChild(&label);
        return label;
    }
    void clear() {
        clearChildren();
        labels.clear();
        addChild(&header);
    }

private:
    WButton header{""};
    std::deque<WLabel> labels;  // 追加时保持 Layout 中的指针有效。
};
}  // namespace TerminalUI
