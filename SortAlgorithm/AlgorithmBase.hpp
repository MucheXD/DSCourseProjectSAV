#pragma once

#include <string_view>
#include <vector>

#include "SortContext.hpp"
#include "SortElement.hpp"

namespace SortAlgorithm {
class AlgorithmBase {
public:
    virtual ~AlgorithmBase() = default;

    void setData(std::vector<SortElement> input);

    void run(bool recording = false);

    const std::vector<SortElement>& getData() const;
    const SortContext& getContext() const;

    virtual std::string_view getName() const = 0;

protected:
    std::vector<SortElement> data;
    SortContext context{data};

    virtual void sort() = 0;
};
}  // namespace SortAlgorithm
