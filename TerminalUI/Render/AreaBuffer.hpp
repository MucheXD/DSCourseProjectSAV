#pragma once

#include <optional>
#include <string>
#include <vector>

#include "RenderBlock.hpp"
#include "Types.hpp"

namespace TerminalUI {

/*

AreaBuffer 二维缓冲区

提供：
bool setBlock(Pos, RenderBlock, <int:maxSize>) 设置单元格
- 如果行越界，返回false，不产生更改
- 如果列起点越界，返回false，不产生更改
- 如果列终点越界，截断超出部分，然后覆盖原有buffer对应位置
- 如果插入位置是space或尾空部分，则直接进行覆盖
- 如果插入位置非space，那么需要对占用的成员进行截断，然后插入
- 第三个参数可选，如果指定，则对插入的截断将在触及行末和触及该值两个条件中取先

bool append(&AreaBuffer, bool:horizontal)
将另一个缓冲区拼接到本缓冲区的右侧或下方
- 如果非延展方向的尺寸不一致，则返回false，不产生更改

vector<bool> operator-(&AreaBuffer) 比较缓冲区
- 按控制台格进行比较，一致的格返回false，不一致的格返回true
- 内部可以先按Block比较，不一致的情况再按照Block.at精细比较
- 如果两个缓冲区尺寸不一致，则返回vector为较大的尺寸，且超出部分均为true

- Block不允许换行，这种情况“应当不发生”，读取时可以使用assert来暴露错误
- Block.width之和应当等于缓冲区长*宽
*/

// buf is row-major: buf[y] holds row y, whose block widths sum to size.w.
class AreaBuffer {
public:
    AreaBuffer(Size size = {0, 0});
    Size getSize() const { return size; }
    bool isZeroSize() const { return size.w == 0 || size.h == 0; }

    bool setBlock(Pos pos, const RenderBlock& block,
                  std::optional<int> maxSize = std::nullopt);
    bool append(const AreaBuffer& other, bool horizontal = true);
    std::vector<bool> operator-(const AreaBuffer& other) const;
    std::string Render() const;
    std::string Render(const std::vector<bool>& diff) const;

    // Helpers used by layouts and widgets; clipping is relative to this area.
    bool fill(Pos pos, Size areaSize, const RenderBlock& block);
    void blit(const AreaBuffer& other, Pos dst);

private:
    struct Cursor {
        size_t blockIdx = 0;
        int offset = 0;
    };

    // Locate the block containing column pos.x on row pos.y.
    Cursor findBlock(Pos pos) const;

    // Append columns [begin, end) of row y to an output sequence.
    void copyInterval(std::vector<RenderBlock>& out, int y, int begin,
                      int end) const;
    Size size;
    // buf[y] holds the blocks of row y; their widths sum to size.w.
    std::vector<std::vector<RenderBlock>> buf;
};

}  // namespace TerminalUI
