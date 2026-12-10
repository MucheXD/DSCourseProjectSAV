#include "AreaBuffer.hpp"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <stdexcept>
#include <utility>

#include "RenderTiming.hpp"

namespace TerminalUI {

AreaBuffer::AreaBuffer(Size sz) : size(sz) {
    if (sz.w < 0 || sz.h < 0) throw std::invalid_argument("negative area size");
    buf.resize(static_cast<size_t>(sz.h));
    if (sz.w == 0) return;
    for (auto& row : buf) {
        RenderBlock space;
        space.setSpace(sz.w);
        row.push_back(std::move(space));
    }
}

AreaBuffer::Cursor AreaBuffer::findBlock(Pos pos) const {
    const auto& row = buf.at(static_cast<size_t>(pos.y));
    int offset = 0;
    for (size_t i = 0; i < row.size(); ++i) {
        int width;
        {
            Timing::Scope timing(Timing::FindWidth);
            width = row[i].getWidth();
        }
        if (pos.x < offset + width) return {i, pos.x - offset};
        offset += width;
    }
    return {row.size(), 0};
}

void AreaBuffer::copyInterval(std::vector<RenderBlock>& out, int y, int begin,
                              int end) const {
    Timing::Scope timing(Timing::CopyInterval);
    int x = 0;
    for (const auto& block : buf.at(static_cast<size_t>(y))) {
        const int next = x + block.getWidth();
        const int left = std::max(begin, x);
        const int right = std::min(end, next);
        if (left < right) {
            RenderBlock part = [&] {
                Timing::Scope timing(Timing::BlockCopy);
                return block;
            }();
            {
                Timing::Scope timing(Timing::BlockCrop);
                part.takeMid(left - x, right - x);
            }
            {
                Timing::Scope timing(Timing::BlockPush);
                out.push_back(std::move(part));
            }
        }
        x = next;
        if (x >= end) break;
    }
}

bool AreaBuffer::setBlock(Pos pos, const RenderBlock& block,
                          std::optional<int> maxSize) {
    Timing::Scope timing(Timing::SetBlock);
    if (pos.x < 0 || pos.x >= size.w || pos.y < 0 || pos.y >= size.h ||
        (maxSize && *maxSize < 0))
        return false;
    assert(block.getText().find('\n') == std::string::npos);
    const int width =
        std::min({block.getWidth(), size.w - pos.x, maxSize.value_or(size.w)});
    if (width <= 0) return true;
    const Cursor cursor = [&] {
        Timing::Scope timing(Timing::FindBlock);
        return findBlock(pos);
    }();
    auto& row = buf.at(static_cast<size_t>(pos.y));
    if (cursor.blockIdx == row.size()) return false;

    const size_t hit = cursor.blockIdx;
    const int hitWidth = row[hit].getWidth();

    // 定位覆盖区间的末块，并算出其右侧需要保留的宽度
    size_t endIdx = hit;
    int remaining = width - (hitWidth - cursor.offset);
    while (remaining > 0 && endIdx + 1 < row.size()) {
        const int blockWidth = row[++endIdx].getWidth();
        remaining -= blockWidth;
    }
    const int tailWidth = remaining < 0 ? -remaining : 0;

    RenderBlock part = [&] {
        Timing::Scope timing(Timing::BlockCopy);
        return block;
    }();
    {
        Timing::Scope timing(Timing::BlockCrop);
        part.takeMid(0, width);
    }

    if (cursor.offset == 0 && endIdx == hit && tailWidth == 0) {
        row[hit] = std::move(part);
        return true;
    }

    std::vector<RenderBlock> pieces;
    pieces.reserve(2);
    pieces.push_back(std::move(part));
    if (tailWidth > 0) {
        RenderBlock tail = row[endIdx];
        tail.takeRight(tailWidth);
        pieces.push_back(std::move(tail));
    }
    // 命中块左侧 [0, offset) 原样保留
    if (cursor.offset > 0) row[hit].takeLeft(cursor.offset);

    const size_t insertPos = hit + (cursor.offset > 0 ? 1 : 0);
    const size_t eraseEnd = endIdx + 1;
    {
        Timing::Scope timing(Timing::Erase);
        row.erase(row.begin() + static_cast<std::ptrdiff_t>(insertPos),
                  row.begin() + static_cast<std::ptrdiff_t>(eraseEnd));
    }
    {
        Timing::Scope timing(Timing::Insert);
        row.insert(row.begin() + static_cast<std::ptrdiff_t>(insertPos),
                   std::make_move_iterator(pieces.begin()),
                   std::make_move_iterator(pieces.end()));
    }
    return true;
}

// 按方向拼接 AreaBuffer
bool AreaBuffer::append(const AreaBuffer& other, bool horizontal) {
    if (horizontal ? size.h != other.size.h : size.w != other.size.w)
        return false;
    // other 可能与 *this 相同（自拼接），因此先记下进入时的形状；
    // 后续只读取 other，新内容全部构建在 merged 中，最后再替换自身。
    const Size baseSize = size;
    const Size otherSize = other.size;
    std::vector<std::vector<RenderBlock>> merged;
    merged.reserve(horizontal ? buf.size() : buf.size() + other.buf.size());
    // 无别名时本缓冲区的行可以直接搬走；自拼接时必须先复制一份旧数据。
    // other 是 const 不影响这一点：被移动的是 *this 自己的 buf，不是 other。
    const bool aliased = &other == this;
    if (horizontal) {
        for (int y = 0; y < baseSize.h; ++y) {
            auto& src = buf.at(static_cast<size_t>(y));
            const auto& appendRow = other.buf.at(static_cast<size_t>(y));
            std::vector<RenderBlock> row =
                aliased ? src : std::move(src);  // 尺寸已保证，直接整行复制
            row.reserve(row.size() + appendRow.size());
            row.insert(row.end(), appendRow.begin(), appendRow.end());
            merged.push_back(std::move(row));
        }
        size.w = baseSize.w + otherSize.w;
    } else {
        merged = aliased ? buf : std::move(buf);
        merged.insert(merged.end(), other.buf.begin(), other.buf.end());
        size.h = baseSize.h + otherSize.h;
    }
    buf = std::move(merged);
    return true;
}

// 将另一个 AreaBuffer 的内容贴到当前画布的指定位置
void AreaBuffer::blit(const AreaBuffer& other, Pos dst) {
    Timing::Scope timing(Timing::Blit);
    // 写入与读取同一缓冲区会破坏遍历中的行数据，明确禁止。
    if (&other == this) throw std::invalid_argument("blit from self");
    for (int y = 0; y < other.size.h; ++y) {
        const int targetY = dst.y + y;
        if (targetY < 0 || targetY >= size.h) continue;
        int x = 0;
        for (const auto& block : other.buf.at(static_cast<size_t>(y))) {
            assert(x + block.getWidth() <= other.size.w);
            const int left = std::max(0, dst.x + x);
            const int right = std::min(size.w, dst.x + x + block.getWidth());
            if (left < right) {
                RenderBlock part = block;
                part.takeMid(left - dst.x - x, right - dst.x - x);
                setBlock({left, targetY}, part);
            }
            x += block.getWidth();
        }
    }
}

bool AreaBuffer::fill(Pos pos, Size areaSize, const RenderBlock& block) {
    Timing::Scope timing(Timing::Fill);
    if (areaSize.w <= 0 || areaSize.h <= 0) return true;

    const int blockWidth = block.getWidth();
    if (blockWidth <= 0) return true;

    // Build one block for the entire row. Never crop a wide character at the
    // right edge; use styled spaces for the remaining columns instead.
    RenderBlock rowBlock;
    rowBlock.setStyle(block.getStyle());
    if (block.isSpace()) {
        rowBlock.setSpace(areaSize.w);
    } else {
        std::string rowText;
        const std::string text = block.getText();
        rowText.reserve(text.size() *
                        static_cast<size_t>(areaSize.w / blockWidth));
        int filled = 0;
        while (filled + blockWidth <= areaSize.w) {
            rowText += text;
            filled += blockWidth;
        }
        if (filled < areaSize.w)
            rowText.append(static_cast<size_t>(areaSize.w - filled), ' ');
        rowBlock.setText(std::move(rowText));
    }

    bool success = true;
    for (int y = 0; y < areaSize.h; ++y) {
        const int targetY = pos.y + y;
        if (targetY < 0 || targetY >= size.h) {
            success = false;
            continue;
        }
        const int left = std::max(0, pos.x);
        const int right = std::min(size.w, pos.x + areaSize.w);
        if (left >= right) {
            success = false;
            continue;
        }
        RenderBlock visible = rowBlock;
        visible.takeMid(left - pos.x, right - pos.x);
        if (!setBlock({left, targetY}, visible)) success = false;
        if (pos.x < 0 || pos.x + areaSize.w > size.w) success = false;
    }
    return success;
}

std::vector<bool> AreaBuffer::operator-(const AreaBuffer& other) const {
    const int w = std::max(size.w, other.size.w);
    const int h = std::max(size.h, other.size.h);
    std::vector<bool> diff(static_cast<size_t>(w) * h, true);
    const int cols = std::min(size.w, other.size.w);
    const int rows = std::min(size.h, other.size.h);
    for (int y = 0; y < rows; ++y) {
        BlocksWidthIterator a(buf.at(static_cast<size_t>(y)));
        BlocksWidthIterator b(other.buf.at(static_cast<size_t>(y)));
        const size_t base = static_cast<size_t>(y) * w;
        for (int x = 0; x < cols;) {
            const RenderBlock& ab = a.block();
            const RenderBlock& bb = b.block();
            // 同起点同宽时整块处理，不必逐字符比较
            if (a.blockColumn() == x && b.blockColumn() == x &&
                ab.getWidth() == bb.getWidth()) {
                const int width = std::min(ab.getWidth(), cols - x);
                // 样式不同则块内每一格都必然不同，直接整块标脏
                if (ab.getStyle() != bb.getStyle()) {
                    a.step(width);
                    b.step(width);
                    x += width;
                    continue;
                }
                if (ab == bb) {
                    std::fill(diff.begin() + base + x,
                              diff.begin() + base + x + width, false);
                    a.step(width);
                    b.step(width);
                    x += width;
                    continue;
                }
            }
            // 回退逐格比较：样式不同直接标脏，避免昂贵的 currentChar
            if (ab.getStyle() == bb.getStyle()) {
                const auto ac = a.currentChar();
                const auto bc = b.currentChar();
                if (ac.text == bc.text && ac.offsetInChar == bc.offsetInChar &&
                    ac.space == bc.space)
                    diff[base + x] = false;
            }
            a.step(1);
            b.step(1);
            ++x;
        }
    }
    return diff;
}

std::string AreaBuffer::Render() const {
    std::string result;
    for (int y = 0; y < size.h; ++y) {
        result += "\033[0m";
        RenderStyle style;
        const auto& row = buf.at(static_cast<size_t>(y));
        size_t index = 0;
        for (int x = 0; x < size.w;) {
            const auto& block = row.at(index++);
            assert(x + block.getWidth() <= size.w);
            result += block.Render(style);
            x += block.getWidth();
        }
        result += "\033[0m\n";
    }
    return result;
}

std::string AreaBuffer::Render(const std::vector<bool>& diff) const {
    if (diff.size() < static_cast<size_t>(size.w) * size.h)
        throw std::invalid_argument("diff smaller than buffer size");
    std::string result;
    for (int y = 0; y < size.h; ++y) {
        const size_t base = static_cast<size_t>(y) * size.w;
        bool active = false;
        RenderStyle style;
        int x = 0;
        for (const auto& block : buf.at(static_cast<size_t>(y))) {
            const int width = block.getWidth();
            assert(x + width <= size.w);
            // 按连续的脏列成段输出，整段只取一次视图
            for (int offset = 0; offset < width;) {
                if (!diff[base + x + offset]) {
                    active = false;
                    ++offset;
                    continue;
                }
                int end = offset;
                while (end < width && diff[base + x + end]) ++end;
                const RenderBlockView view =
                    block.takeViewByChar(offset, end - offset);
                if (!active) {
                    // 视图可能已向外对齐到字符起点，光标需落在首字符上
                    result +=
                        "\033[" + std::to_string(y + 1) + ";" +
                        std::to_string(x + offset - view.columnOffset + 1) +
                        "H\033[0m";
                    style = RenderStyle{};
                }
                result += view.Render(style);
                active = true;
                offset = end;
            }
            x += width;
        }
        if (active) result += "\033[0m";
    }
    if (!result.empty()) result += "\033[0m";
    return result;
}
}  // namespace TerminalUI
