#pragma once

namespace TerminalUI {

struct Event {
    enum class Type { Control, Alt, Arrow, Raw } type;
    enum class Arrow : char { Up, Down, Left, Right };
    enum class Ctrl : char { Esc, Enter };
    enum class Key : char { Backspace = 0x7f, Tab = 0x09 };
    bool operator==(const Arrow& other) const {
        return type == Type::Arrow && data == static_cast<char>(other);
    }
    bool operator==(const Ctrl& other) const {
        if (type != Type::Control) return false;
        // 冷知识: Ctrl+[ 与 Esc 在终端字节层面同构, 所以你可以互相触发
        if (other == Ctrl::Esc && data == 0x5b) return true;
        // Ctrl+J 与 Enter 同构
        if (other == Ctrl::Enter && data == 0x4a) return true;
        return false;
    }
    bool operator==(const Key& other) const {
        return type == Type::Raw && data == static_cast<char>(other);
    }
    char data;
    /*
    Control: (data) logical key ASCII ('@'-'_'), Ctrl+[ and Esc are both 0x5B
    Alt: (ESC)+(data)ascii
    Arrow: (ESC)+('['|'O')+A-D
    Raw: (data)ascii
    */
};

struct Size {
    int w = 0, h = 0;
    int extent(bool horizontal) const { return horizontal ? w : h; }
    bool operator==(const Size& other) const {
        return w == other.w && h == other.h;
    }
    bool operator!=(const Size& other) const { return !(*this == other); }
};

struct Pos {
    int x = 0, y = 0;
};

}  // namespace TerminalUI