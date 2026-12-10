#include "RenderBlock.hpp"

#include <algorithm>
#include <stdexcept>

#include "RenderTiming.hpp"

namespace TerminalUI {

// 逐个解码 UTF-8 码点并累计显示宽度；无效字节按 '?' 处理
int getTextVisualWidth(const std::string& text,
                       std::vector<std::pair<size_t, int>>* characters) {
    Timing::Scope timing(Timing::TextWidth);
    int width = 0;
    for (size_t pos = 0; pos < text.size();) {
        const size_t start = pos;
        const auto byte = [&](size_t i) {
            return static_cast<unsigned char>(text[i]);
        };
        unsigned char c = byte(pos);
        char32_t cp = '?';
        size_t length = 1;
        if ((c & 0x80) == 0) {
            cp = c;
        } else {
            size_t expected = 0;
            char32_t decoded = 0;
            if ((c & 0xE0) == 0xC0) {
                expected = 2;
                decoded = c & 0x1F;
            } else if ((c & 0xF0) == 0xE0) {
                expected = 3;
                decoded = c & 0x0F;
            } else if ((c & 0xF8) == 0xF0) {
                expected = 4;
                decoded = c & 0x07;
            }
            if (expected != 0 && expected <= text.size() - pos) {
                bool valid = true;
                for (size_t i = 1; i < expected; ++i) {
                    unsigned char next = byte(pos + i);
                    if ((next & 0xC0) != 0x80) {
                        valid = false;
                        break;
                    }
                    decoded = (decoded << 6) | (next & 0x3F);
                }
                if (valid && !((expected == 2 && decoded < 0x80) ||
                               (expected == 3 && decoded < 0x800) ||
                               (expected == 4 && decoded < 0x10000) ||
                               (decoded >= 0xD800 && decoded <= 0xDFFF) ||
                               decoded > 0x10FFFF)) {
                    cp = decoded;
                    length = expected;
                }
            }
        }
        pos += length;

        int charWidth = 1;
        if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) {
            charWidth = 0;
        } else if (cp >= 0x1100 &&
                   (cp <= 0x115F || cp == 0x2329 || cp == 0x232A ||
                    (cp >= 0x2E80 && cp <= 0xA4CF && cp != 0x303F) ||
                    (cp >= 0xAC00 && cp <= 0xD7A3) ||
                    (cp >= 0xF900 && cp <= 0xFAFF) ||
                    (cp >= 0xFE10 && cp <= 0xFE19) ||
                    (cp >= 0xFE30 && cp <= 0xFE6F) ||
                    (cp >= 0xFF01 && cp <= 0xFF60) ||
                    (cp >= 0xFFE0 && cp <= 0xFFE6) ||
                    (cp >= 0x20000 && cp <= 0x3FFFF))) {
            charWidth = 2;
        }
        width += charWidth;
        if (characters) characters->emplace_back(pos - start, charWidth);
    }
    return width;
}

std::string RenderBlock::Render(RenderStyle& prevStyle) const {
    const std::string output = isSpace() ? std::string(spaceWidth, ' ') : text;
    if (prevStyle == style) return output;
    prevStyle = style;
    return style.Render() + output;
}

int RenderBlock::getWidth() const {
    if (isSpace())
        return spaceWidth;
    else if (textWidthCache != -1) {
        Timing::hit(Timing::WidthHit);
        return textWidthCache;
    } else
        return textWidthCache = getTextVisualWidth(text);
}

void RenderBlock::setText(std::string newText) {
    Timing::Scope timing(Timing::Normalize);
    std::string normalized;
    normalized.reserve(newText.size());
    for (char ch : newText) {
        if (ch == '\n')
            normalized += "⏎";
        else
            normalized += ch;
    }
    text = std::move(normalized);
    textWidthCache = -1;
}

void RenderBlock::setSpace(int width) {
    spaceWidth = width;
    text.clear();
    textWidthCache = -1;
}

RenderBlock RenderBlock::at(int offset) const { return atChar(offset).first; }

std::pair<RenderBlock, int> RenderBlock::atChar(int offset) const {
    if (offset < 0 || offset >= getWidth())
        throw std::out_of_range("RenderBlock offset out of range");
    if (isSpace()) return {RenderBlock("", style), 0};

    std::vector<std::pair<size_t, int>> characters;
    getTextVisualWidth(text, &characters);
    size_t pos = 0;
    int column = 0;
    for (const auto& [bytes, width] : characters) {
        if (offset >= column && offset - column < width)
            return {RenderBlock(text.substr(pos, bytes), style),
                    offset - column};
        pos += bytes;
        column += width;
    }
    throw std::out_of_range("RenderBlock offset out of range");
}

bool RenderBlock::operator==(const RenderBlock& other) const {
    return text == other.text && style == other.style;
}

bool RenderBlock::operator!=(const RenderBlock& other) const {
    return !(*this == other);
}

std::optional<RenderBlock> RenderBlock::operator-(
    const RenderBlock& other) const {
    if (*this == other) return std::nullopt;
    return *this;
}

void RenderBlock::takeLeft(int width, bool useEllipsis) {
    take(width, useEllipsis, true);
}

void RenderBlock::takeRight(int width, bool useEllipsis) {
    take(width, useEllipsis, false);
}

void RenderBlock::takeMid(int begin, int end) {
    const int width = getWidth();
    if (begin < 0 || end < begin || end > width)
        throw std::out_of_range("RenderBlock interval out of range");
    if (end < width) takeLeft(end, false);
    if (begin > 0) takeRight(end - begin, false);
}

void RenderBlock::take(int width, bool useEllipsis, bool left) {
    width = std::max(0, width);
    if (isSpace()) {
        spaceWidth = width;
        return;
    }
    std::vector<std::pair<size_t, int>> characters;
    int originalWidth = textWidthCache;
    // 需要截断时需要拿到字符边界，因此必须调用一次 getTextVisualWidth
    if (originalWidth < 0 || originalWidth > width)
        originalWidth = getTextVisualWidth(text, &characters);
    textWidthCache = originalWidth;
    if (originalWidth <= width) return;
    if (width == 0) {
        setSpace(0);
        return;
    }

    const int limit = width - (useEllipsis ? 1 : 0);
    int keptWidth = 0;
    size_t boundary = left ? 0 : text.size();
    for (size_t i = 0; i < characters.size(); ++i) {
        const auto& [bytes, charWidth] =
            characters[left ? i : characters.size() - 1 - i];
        if (keptWidth + charWidth > limit) break;
        keptWidth += charWidth;
        if (left)
            boundary += bytes;
        else
            boundary -= bytes;
    }
    const bool addEllipsis = useEllipsis;
    const int padding = width - keptWidth - (addEllipsis ? 1 : 0);
    const std::string marker = addEllipsis ? "…" : "";
    if (left)
        text = text.substr(0, boundary) + marker + std::string(padding, ' ');
    else
        text = std::string(padding, ' ') + marker + text.substr(boundary);
    textWidthCache = -1;
}

}  // namespace TerminalUI
