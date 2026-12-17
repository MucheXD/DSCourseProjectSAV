#pragma once

#include <stop_token>
#include <string_view>
#include <vector>

#include "SortContext.hpp"
#include "SortElement.hpp"

namespace SortAlgorithm {
class AlgorithmBase {
public:
    virtual ~AlgorithmBase() = default;

    void setData(std::vector<SortElement> input);

    // 低开销协作取消接口：token 被请求停止时尽快中断并返回 false。
    bool run(bool recording = false, std::stop_token token = {});

    const std::vector<SortElement>& getData() const;
    // 移交数据所有权，调用后实例的数据为空。
    std::vector<SortElement> takeData();
    const SortContext& getContext() const;

    virtual std::string_view getName() const = 0;

protected:
    std::vector<SortElement> data;
    SortContext context{data};
    std::stop_token cancelToken;

    // 各算法在循环边界调用；被取消时返回 true。
    bool canceled() const { return cancelToken.stop_requested(); }

    virtual void sort() = 0;
};
}  // namespace SortAlgorithm
