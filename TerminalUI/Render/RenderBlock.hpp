#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "RenderStyle.hpp"

namespace TerminalUI {

class RenderBlock;

// 逐个解码 UTF-8 码点并累计显示宽度；无效字节按 '?' 处理
int getTextVisualWidth(
    const std::string& text,
    std::vector<std::pair<size_t, int>>* characters = nullptr);
int getCharByteCount(char character);

/*

RenderBlock 设计思路

RenderBlock 是可变长度的渲染基本单元：有文本时宽度为文本的视觉宽度，
无文本时由 spaceWidth 指定宽度。

at(offset) 按终端列偏移返回包含完整字符和原样式的副本，
宽字符占据的多个列指向同一字符；空白块返回单列空白块。
== 和 != 仅比较文本与样式；相减时相同则返回空，否则返回左操作数。
截断按字符边界及视觉宽度进行，需要时用宽度为 1 的省略号和空格补足。
不允许换行，如果输入出现了换行符，替换为“⏎”（宽度为1）

AreaBuffer 需要提供统一的接口来读写区域内的 RenderBlock
因为 AreaBuffer 将作为 RenderBlock 行列映射的唯一口径

例如，当在一个空 RenderBlock 中间插入文本时，
AreaBuffer 需要将它拆成三个；
当在一个长度为 2 的文本 RenderBlock 的第二位插入文本时，
AreaBuffer 需要连带清理它的第一位
同时 AreaBuffer 还需要负责处理行对齐问题。

*/

struct RenderBlockView {
    const RenderStyle& style;
    const std::string_view text;
    const int width;
    const int offsetInChar;
    const bool space = false;
    const int columnOffset = 0;
    std::string Render() const;
    std::string Render(RenderStyle& prevStyle) const;
};

class BlocksWidthIterator {
public:
    explicit BlocksWidthIterator(const std::vector<RenderBlock>& blocks);
    void step(int width);
    RenderBlockView current() const;
    int blockColumn() const { return column - columnInBlock; }
    const RenderBlock& block() const;
    RenderBlockView currentChar() const;

private:
    const std::vector<RenderBlock>& blocks;
    size_t blockIdx = 0;
    int columnInBlock = 0;
    int column = 0;
};

class RenderBlock {
public:
    RenderBlock(std::string text = "", RenderStyle style = {}) : style(style) {
        setText(std::move(text));
    }

    std::string Render() const {
        return style.Render() +
               (isSpace() ? std::string(spaceWidth, ' ') : text);
    }

    // 与上一格样式做差分，返回使终端进入本格样式所需的输出
    std::string Render(RenderStyle& prevStyle) const;
    int getWidth() const;
    // offset 为终端列偏移；越界时抛出 std::out_of_range。
    RenderBlockView at(int offset) const;
    RenderBlockView takeView(int offset, int width) const;
    bool operator==(const RenderBlock& other) const;
    bool operator!=(const RenderBlock& other) const;
    std::optional<RenderBlock> operator-(const RenderBlock& other) const;

    void setSpace(int width);
    void takeLeft(int width, bool useEllipsis = false);
    void takeRight(int width, bool useEllipsis = false);
    void takeMid(int begin, int end);  // range [begin, end)

    inline bool isSpace() const { return !text.size(); }
    void setText(std::string newText);
    inline std::string getText() const { return text; }
    inline void setStyle(const RenderStyle& newStyle) { style = newStyle; }
    inline RenderStyle getStyle() const { return style; }

private:
    void take(int width, bool useEllipsis, bool left);

    std::string text;
    mutable int textWidthCache = -1;
    RenderStyle style;
    int spaceWidth = 1;
};

}  // namespace TerminalUI