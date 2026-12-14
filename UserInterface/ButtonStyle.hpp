#pragma once
#include "Widgets/WButton.hpp"

inline void styleButton(TerminalUI::WButton& button,
                        TerminalUI::RenderStyle::Color background) {
    using Color = TerminalUI::RenderStyle::Color;
    using Flag = TerminalUI::RenderStyle::Flag;
    button.setStyles({Color::Black, background, Flag::Bold},
                     {Color::Black, background, Flag::Bold | Flag::Underline});
}
