#include "RenderBlock.hpp"

#include <algorithm>
#include <stdexcept>

#include "RenderTiming.hpp"

namespace TerminalUI {

namespace {

struct DecodedCharMeta {
    size_t byteCount;
    int width;
};

int getCharByteCount(char character) {
    const auto c = static_cast<unsigned char>(character);
    if ((c & 0x80) == 0) return 1;
    if ((c & 0xC0) != 0xC0) return 0;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 0;
}

DecodedCharMeta decodeFirstChar(const char* data, size_t size) {
    if (size == 0) return {0, 0};
    const auto byte = [&](size_t i) {
        return static_cast<unsigned char>(data[i]);
    };
    const unsigned char c = byte(0);
    char32_t cp = '?';
    size_t length = 1;
    if ((c & 0x80) == 0) {
        cp = c;
    } else {
        const size_t expected = static_cast<size_t>(getCharByteCount(data[0]));
        char32_t decoded = 0;
        if ((c & 0xE0) == 0xC0)
            decoded = c & 0x1F;
        else if ((c & 0xF0) == 0xE0)
            decoded = c & 0x0F;
        else if ((c & 0xF8) == 0xF0)
            decoded = c & 0x07;
        if (expected >= 2 && expected <= size) {
            bool valid = true;
            for (size_t i = 1; i < expected; ++i) {
                const unsigned char next = byte(i);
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
    int width = 1;
    if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0))
        width = 0;
    else if (cp >= 0x1100 && (cp <= 0x115F || cp == 0x2329 || cp == 0x232A ||
                              (cp >= 0x2E80 && cp <= 0xA4CF && cp != 0x303F) ||
                              (cp >= 0xAC00 && cp <= 0xD7A3) ||
                              (cp >= 0xF900 && cp <= 0xFAFF) ||
                              (cp >= 0xFE10 && cp <= 0xFE19) ||
                              (cp >= 0xFE30 && cp <= 0xFE6F) ||
                              (cp >= 0xFF01 && cp <= 0xFF60) ||
                              (cp >= 0xFFE0 && cp <= 0xFFE6) ||
                              (cp >= 0x20000 && cp <= 0x3FFFF)))
        width = 2;
    return {length, width};
}

// 逐个解码 UTF-8 码点并累计显示宽度；无效字节按 '?' 处理
int getTextVisualWidth(
    const std::string& text,
    std::vector<std::pair<size_t, int>>* characters = nullptr) {
    Timing::Scope timing(Timing::TextWidth);
    int width = 0;
    for (size_t pos = 0; pos < text.size();) {
        const DecodedCharMeta decoded =
            decodeFirstChar(text.data() + pos, text.size() - pos);
        pos += decoded.byteCount;
        width += decoded.width;
        if (characters)
            characters->emplace_back(decoded.byteCount, decoded.width);
    }
    return width;
}

}  // namespace

std::string RenderBlockView::Render() const {
    return style.Render() + (space
                                 ? std::string(static_cast<size_t>(width), ' ')
                                 : std::string(text));
}

std::string RenderBlockView::Render(RenderStyle& prevStyle) const {
    const std::string output =
        space ? std::string(static_cast<size_t>(width), ' ')
              : std::string(text);
    if (prevStyle == style) return output;
    prevStyle = style;
    return style.Render() + output;
}

BlocksWidthIterator::BlocksWidthIterator(const std::vector<RenderBlock>& blocks)
    : blocks(blocks) {}

const RenderBlock& BlocksWidthIterator::block() const {
    return blocks.at(blockIdx);
}

RenderBlockView BlocksWidthIterator::current() const {
    if (block().isSpace())
        return {block().getStyle(),
                {},
                block().getWidth() - columnInBlock,
                0,
                true};
    return block().takeViewByChar(columnInBlock,
                                  block().getWidth() - columnInBlock);
}

RenderBlockView BlocksWidthIterator::currentChar() const {
    if (block().isSpace()) return {block().getStyle(), {}, 1, 0, true};
    return block().takeViewByChar(columnInBlock, 1);
}

void BlocksWidthIterator::step(int width) {
    if (width < 0) throw std::invalid_argument("negative iterator step");
    column += width;
    while (blockIdx < blocks.size()) {
        const int remaining = block().getWidth() - columnInBlock;
        if (width < remaining) {
            columnInBlock += width;
            return;
        }
        width -= remaining;
        ++blockIdx;
        columnInBlock = 0;
        if (width == 0) return;
    }
    if (width != 0) throw std::out_of_range("BlocksWidthIterator step");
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

RenderBlockView RenderBlock::at(int offset) const {
    if (offset < 0 || offset >= getWidth())
        throw std::out_of_range("RenderBlock offset out of range");
    if (isSpace()) return {style, std::string_view{}, 1, 0, true};
    size_t pos = 0;
    int column = 0;
    while (pos < text.size()) {
        int bytes = getCharByteCount(text[pos]);
        if (bytes == 0 || pos + static_cast<size_t>(bytes) > text.size())
            bytes = 1;
        const int width =
            decodeFirstChar(text.data() + pos, text.size() - pos).width;
        if (offset >= column && offset - column < width)
            return {
                style,
                std::string_view(text).substr(pos, static_cast<size_t>(bytes)),
                width, offset - column};
        pos += bytes;
        column += width;
    }
    throw std::out_of_range("RenderBlock offset out of range");
}

RenderBlockView RenderBlock::takeViewByChar(int offset, int width) const {
    if (offset < 0 || width < 0 || offset + width > getWidth())
        throw std::out_of_range("RenderBlock view interval out of range");
    if (isSpace()) return {style, std::string_view{}, width, 0, true};
    if (width == 0) return {style, std::string_view(text).substr(0, 0), 0, 0};
    auto first = at(offset);
    size_t begin = static_cast<size_t>(first.text.data() - text.data());
    int endColumn = offset + width;
    size_t end = begin;
    int col = offset - first.offsetInChar;
    while (end < text.size() && col < endColumn) {
        int bytes = getCharByteCount(text[end]);
        if (bytes == 0 || end + static_cast<size_t>(bytes) > text.size())
            bytes = 1;
        const int charWidth =
            decodeFirstChar(text.data() + end, text.size() - end).width;
        end += static_cast<size_t>(bytes);
        col += charWidth;
    }
    return {style,
            std::string_view(text).substr(begin, end - begin),
            col - (offset - first.offsetInChar),
            first.offsetInChar,
            false,
            offset - first.offsetInChar};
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
