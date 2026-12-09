#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace TerminalUI {
class RenderStyle {
public:
    enum class Color : uint8_t {
        Default = 39,
        Black = 30,
        Red = 31,
        Green = 32,
        Yellow = 33,
        Blue = 34,
        Purple = 35,
        Aqua = 36,
        White = 37,
        Gray = 90
    };
    enum class Flag : uint16_t {
        Bold = 1 << 0,
        Underline = 1 << 1,
        Invert = 1 << 2
    };

    RenderStyle(std::variant<Color, int> fg = Color::Default,
                std::variant<Color, int> bg = Color::Default,
                Flag flags = static_cast<Flag>(0))
        : fgColor(fg), bgColor(bg), flags(flags) {};

    // Color 为预设 ANSI 色，int 为 0xRRGGBB 真彩色
    std::variant<Color, int> fgColor = Color::Default;
    std::variant<Color, int> bgColor = Color::Default;
    Flag flags = static_cast<Flag>(0);

    bool operator==(const RenderStyle&) const = default;

    friend constexpr Flag operator|(Flag lhs, Flag rhs) {
        return static_cast<Flag>(static_cast<uint16_t>(lhs) |
                                 static_cast<uint16_t>(rhs));
    }
    friend constexpr Flag operator&(Flag lhs, Flag rhs) {
        return static_cast<Flag>(static_cast<uint16_t>(lhs) &
                                 static_cast<uint16_t>(rhs));
    }
    constexpr Flag& operator|=(Flag rhs) { return flags = flags | rhs; }

    std::string Render() const {
        std::string result = "\033[0";
        if ((flags & Flag::Bold) != static_cast<Flag>(0)) result += ";1";
        if ((flags & Flag::Underline) != static_cast<Flag>(0)) result += ";4";
        if ((flags & Flag::Invert) != static_cast<Flag>(0)) result += ";7";
        result += ";" + ColorCode(fgColor, false);
        result += ";" + ColorCode(bgColor, true);
        return result + "m";
    }

private:
    static std::string ColorCode(const std::variant<Color, int>& color,
                                 bool isBackground) {
        if (color.index() == 0)
            return std::to_string(static_cast<int>(std::get<Color>(color)) +
                                  (isBackground ? 10 : 0));
        int rgb = std::get<int>(color);
        return (isBackground ? "48;2;" : "38;2;") +
               std::to_string((rgb >> 16) & 0xFF) + ";" +
               std::to_string((rgb >> 8) & 0xFF) + ";" +
               std::to_string(rgb & 0xFF);
    }
};
}  // namespace TerminalUI
