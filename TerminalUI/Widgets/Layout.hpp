#pragma once
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../Render/LogicComponent.hpp"
#include "../Render/Types.hpp"
#include "WSpace.hpp"

namespace TerminalUI {

namespace {
static WSpace* globalSpacer = new WSpace({0, 0});
}

class Layout : public LogicComponent {
public:
    explicit Layout(bool isHorizontal = true) : isHorizontal(isHorizontal) {}

    void setHorizontal(bool horizontal) { isHorizontal = horizontal; }
    bool getHorizontal() const { return isHorizontal; }

    // 延展方向累加子组件期望长度，非延展方向取最大值。
    Size getPreferredSize() override {
        int sizeInDirection = 0, crossSize = 0;
        for (LogicComponent* child : children) {
            const Size childSize = child->getPreferredSize();
            sizeInDirection += childSize.extent(isHorizontal);
            crossSize = std::max(crossSize, childSize.extent(!isHorizontal));
        }
        return isHorizontal ? Size{sizeInDirection, crossSize}
                            : Size{crossSize, sizeInDirection};
    }
    AreaBuffer Render(Size sz, bool focused = false) override {
        if (children.empty()) return AreaBuffer(sz);
        const std::vector<int> alloted =
            calculateAllotedSizes(sz.extent(isHorizontal));
        AreaBuffer buffer;
        for (size_t i = 0; i < children.size(); ++i) {
            Size childSize =
                isHorizontal ? Size{alloted[i], sz.h} : Size{sz.w, alloted[i]};
            AreaBuffer child = children[i]->Render(
                childSize,
                focused && focusing >= 0 && i == static_cast<size_t>(focusing));
            if (child.getSize() != childSize)
                throw std::invalid_argument(
                    "child Render size does not match requested size");
            if (i == 0) {
                buffer = std::move(child);
            } else if (!buffer.append(child, isHorizontal)) {
                throw std::logic_error(
                    "child Render size incompatible with layout direction");
            }
        }
        return buffer;
    }

    void addChild(LogicComponent* child, int scaleWeight = 0) {
        // 初始焦点落在第一个可聚焦的子组件上，避免首次按键被空组件吞掉。
        const bool hadFocus = focusing >= 0;
        children.push_back(child);
        preferredScales.push_back(scaleWeight);
        if (!hadFocus && child->isFocusable())
            focusing = static_cast<int>(children.size()) - 1;
    }

    void addSpacer() { addChild(globalSpacer, INT32_MAX); }

    // 有任一子组件可聚焦时，本容器才可被父容器聚焦。
    bool isFocusable() override {
        for (LogicComponent* child : children)
            if (child->isFocusable()) return true;
        return false;
    }

    bool onEvent(Event e) override {
        if (focusing >= 0 && static_cast<size_t>(focusing) < children.size() &&
            children[static_cast<size_t>(focusing)]->onEvent(e))
            return true;
        if (e.type != Event::Type::Arrow) return false;
        const bool forward =
            isHorizontal ? e == Event::Arrow::Right : e == Event::Arrow::Down;
        const bool backward =
            isHorizontal ? e == Event::Arrow::Left : e == Event::Arrow::Up;
        if (!forward && !backward) return false;
        return moveFocus(forward ? 1 : -1);
    }

private:
    int offset = 0;
    bool isHorizontal = true;
    std::vector<int> preferredScales;
    std::vector<LogicComponent*> children;
    int focusing = -1;

    // 目前认为父组件因为状态改变暂时选中不可聚焦子组件是可接受的行为
    // // 把焦点收敛到某个可聚焦子组件，跳过不可聚焦的组件。
    // void ensureFocus() {
    //     if (focusing >= 0 && static_cast<size_t>(focusing) < children.size()
    //     &&
    //         children[static_cast<size_t>(focusing)]->isFocusable())
    //         return;
    //     focusing = -1;
    //     for (size_t i = 0; i < children.size(); ++i) {
    //         if (children[i]->isFocusable()) {
    //             focusing = static_cast<int>(i);
    //             return;
    //         }
    //     }
    // }

    // 沿 step 方向找下一个可聚焦子组件，越界则保持原状。
    bool moveFocus(int step) {
        const int n = static_cast<int>(children.size());
        for (int i = focusing + step; i >= 0 && i < n; i += step) {
            if (children[static_cast<size_t>(i)]->isFocusable()) {
                focusing = i;
                return true;
            }
        }
        return false;
    }

    /*
    记 w[i] 为 child 期望尺寸, s[i] 为 scale 份额（无有效 scale 时均分）,
    N = sum(w), S = sum(s), 目标是在 sum(alloted) == total 下：

    - 期望尺寸优先：alloted[i] >= w[i]（仅在总空间不足时才被打破）。
    - 富余空间尽量贴合 scale 比例：alloted 尽量等于 s[i] * total / S。
    - 空间不足时最小化最大压缩率 max(1 - alloted[i] / w[i])。

    两个阶段：
    1. 放大（N <= total）：解 alloted[i] = max(w[i], λ * s[i])。
       由于 λ * s[i] 是 scale 份额的整体缩放，λ 随可用空间单调递增，
       λ == S/total 时恰好等于 scale 比例；被 w[i] 抬高的格子会把 λ 压低，
       从而把多出来的空间让给「填不满」的格子。λ 用二分求得。
       w[i] == 0 且 s[i] 很大的格子表现为弹簧：空间多时被拉长，
       空间少时因压缩率恒为 0 而先被压扁。
    2. 压缩（N > total）：alloted[i] = w[i] * total / N。
       等比压缩使所有格子压缩率相同，即 minimax 最优解；
       w[i] == 0 的格子天然得到 0。
    余数用最大余数法分配，保证 sum(alloted) 精确等于 total。
    */
    std::vector<int> calculateAllotedSizes(int total) {
        const int n = static_cast<int>(children.size());
        if (n == 0) return {};

        std::vector<int> desired(n);
        long long desiredSum = 0;
        for (int i = 0; i < n; ++i) {
            desired[i] = std::max(
                0, children[i]->getPreferredSize().extent(isHorizontal));
            desiredSum += desired[i];
        }
        if (total <= 0) return std::vector<int>(n, 0);

        // scale 数量与 children 不一致或全为 0 时，视为均分。
        std::vector<double> share(n, 1.0);
        double shareSum = static_cast<double>(n);
        if (static_cast<int>(preferredScales.size()) == n) {
            long long scaleSum = 0;
            for (int x : preferredScales) scaleSum += std::max(0, x);
            if (scaleSum > 0) {
                shareSum = 0.0;
                for (int i = 0; i < n; ++i) {
                    share[i] = std::max(0, preferredScales[i]);
                    shareSum += share[i];
                }
            }
        }

        std::vector<int> alloted(n, 0);
        std::vector<double> exact(n, 0.0);

        if (desiredSum <= total) {
            // 求最大的 λ 使 sum(max(w[i], λ * s[i])) <= total。
            // λ = total / shareSum 恰好是纯 scale 比例分配，也是 λ 的上界。
            double lo = 0.0, hi = total / shareSum;
            auto filled = [&](double lambda) {
                double sum = 0.0;
                for (int i = 0; i < n; ++i)
                    sum += std::max(static_cast<double>(desired[i]),
                                    lambda * share[i]);
                return sum;
            };
            if (filled(hi) <= static_cast<double>(total)) {
                lo = hi;  // 已经贴满 scale，无富余可放大
            } else {
                for (int it = 0; it < 64; ++it) {
                    double mid = (lo + hi) / 2;
                    if (filled(mid) > static_cast<double>(total))
                        hi = mid;
                    else
                        lo = mid;
                }
            }
            for (int i = 0; i < n; ++i)
                exact[i] =
                    std::max(static_cast<double>(desired[i]), lo * share[i]);
        } else {
            for (int i = 0; i < n; ++i)
                exact[i] = static_cast<double>(desired[i]) * total / desiredSum;
        }

        long long used = 0;
        std::vector<std::pair<double, int>> fractional;
        for (int i = 0; i < n; ++i) {
            alloted[i] = static_cast<int>(std::floor(exact[i]));
            used += alloted[i];
            fractional.emplace_back(exact[i] - alloted[i], i);
        }
        std::stable_sort(
            fractional.begin(), fractional.end(),
            [](const std::pair<double, int>& a,
               const std::pair<double, int>& b) { return a.first > b.first; });

        // 最大余数法补齐，保证总和精确等于 total。
        for (size_t k = 0; used < total; ++k, ++used)
            ++alloted[fractional[k % n].second];
        for (size_t k = fractional.size(); used > total && k > 0; --k) {
            int idx = fractional[k - 1].second;
            if (alloted[idx] > 0) {
                --alloted[idx];
                --used;
            }
        }
        return alloted;
    }
};
}  // namespace TerminalUI