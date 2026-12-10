#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace TerminalUI::Timing {

enum Stage { Frame, TerminalSize, Compose, LayoutSizes, Fill, Blit, SetBlock,
             Normalize, TextWidth, Diff, Encode, Write, Flush, Save,
             CopyInterval, BlockCopy, BlockCrop, BlockPush, FindBlock,
             Erase, Insert, FindWidth, WidthHit, Count };
struct Sample {
    std::uint64_t calls = 0;
    double inclusive = 0;
    double exclusive = 0;
};
inline thread_local std::array<Sample, Count> samples{};
inline thread_local bool active = false;

// Nested scopes charge child time to their parent to expose exclusive costs.
class Scope {
    using Clock = std::chrono::steady_clock;
    inline static thread_local Scope* current = nullptr;
    Stage stage;
    Scope* parent;
    Clock::time_point start;
    double children = 0;
    bool enabled;
public:
    explicit Scope(Stage value) : stage(value), parent(current), enabled(active) {
        if (enabled) {
            start = Clock::now();
            current = this;
        }
    }
    ~Scope() {
        if (!enabled) return;
        const double elapsed = std::chrono::duration<double, std::micro>(
            Clock::now() - start).count();
        auto& sample = samples[stage];
        ++sample.calls;
        sample.inclusive += elapsed;
        sample.exclusive += elapsed - children;
        if (parent) parent->children += elapsed;
        current = parent;
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
};

// 只计次数、不计时间的埋点，用于开销本身极小的分支（如缓存命中）。
inline void hit(Stage stage) {
    if (!active) return;
    ++samples[stage].calls;
}

inline bool begin() {
    static const bool enabled = std::getenv("TUI_TIMING_CSV") != nullptr;
    samples = {};
    active = enabled;
    return enabled;
}

inline void finish(int width, int height, bool full) {
    active = false;
    static std::ofstream output;
    static std::uint64_t frame = 0;
    if (!output.is_open()) {
        output.open(std::getenv("TUI_TIMING_CSV"));
        if (!output) throw std::runtime_error("Cannot open TUI_TIMING_CSV");
        output << "frame,width,height,full,stage,calls,inclusive_us,exclusive_us\n";
    }
    constexpr std::array names{"frame", "terminal_size", "compose", "layout_sizes",
        "fill", "blit", "set_block", "normalize", "text_width", "diff",
        "encode", "write", "flush", "save", "copy_interval", "block_copy",
        "block_crop", "block_push", "find_block", "erase", "insert",
        "find_width", "width_hit"};
    ++frame;
    for (int i = 0; i < Count; ++i) {
        const auto& s = samples[i];
        output << frame << ',' << width << ',' << height << ',' << full << ','
               << names[i] << ',' << s.calls << ',' << s.inclusive << ','
               << s.exclusive << '\n';
    }
    output.flush();
    if (!output) throw std::runtime_error("Cannot write TUI_TIMING_CSV");
}
}  // namespace TerminalUI::Timing
