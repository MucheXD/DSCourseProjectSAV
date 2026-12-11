#pragma once

#include "AreaBuffer.hpp"
#include "Types.hpp"

namespace TerminalUI {

class LogicComponent {
public:
    virtual ~LogicComponent() = default;
    virtual Size getPreferredSize() = 0;
    virtual AreaBuffer Render(Size sz, bool focused = false) = 0;
    virtual bool onEvent([[maybe_unused]] Event e) { return false; }
    virtual bool isFocusable() { return false; }
};

/*
LayoutComponent 会在一个方向上延展而在另一个方向被限制为 size
如果 size=0，则它会占满父容器
如果 offset!=0，则它会在父容器中以非延展方向偏移 offset 个单位
*/

/*
决定渲染区实际大小时，widget 表达的期望大小优先，随后是 scale 表达的大小
如果 widget 表达的大小超过 scale 分配的大小，则延展分配的大小
如果多个 widget 竞争大小，则比较 widget 压缩比例（压缩/期望）最小的压缩
如果 widget 表达的大小小于 scale 分配的大小，则采用 scale 分配的大小
特别地：如果一个 widget 表达大小为 0 但 scale 为很大的值，则其行为类似于弹簧
因为：
当空间足够时，会因为尽量满足 scale 而拓展该格；
当空间不足时，由于压缩比例始终为零（0/0），所以总是优先压缩该格；
*/

}  // namespace TerminalUI