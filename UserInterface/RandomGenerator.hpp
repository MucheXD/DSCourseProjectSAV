#pragma once

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

class RandomGenerator {
public:
    RandomGenerator() : engine(std::random_device{}()) {}

    int integer(int minimum, int maximum) {
        validateRange(minimum, maximum);
        return std::uniform_int_distribution<int>(minimum, maximum)(engine);
    }

    std::vector<int> integers(std::size_t count, int minimum, int maximum) {
        validateRange(minimum, maximum);
        std::vector<int> values;
        values.reserve(count);
        std::uniform_int_distribution<int> distribution(minimum, maximum);
        for (std::size_t i = 0; i < count; ++i)
            values.push_back(distribution(engine));
        return values;
    }

    void shuffle(std::vector<int>& values) {
        std::shuffle(values.begin(), values.end(), engine);
    }

private:
    static void validateRange(int minimum, int maximum) {
        if (minimum > maximum)
            throw std::invalid_argument("Random range minimum exceeds maximum");
    }

    std::mt19937 engine;
};
