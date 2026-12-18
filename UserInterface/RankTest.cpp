#include "RankMode.hpp"

using namespace TerminalUI;

int main() {
    RankMode page;
    const Event enter{Event::Type::Control, 'J'};
    auto arrow = [&](Event::Arrow key) {
        return page.onEvent({Event::Type::Arrow, static_cast<char>(key)});
    };
    auto screen = [&] { return page.Render({220, 20}, true).Render(); };
    auto has = [&](const char* word) {
        return screen().find(word) != std::string::npos;
    };
    if (!has("20,000") || !has("AlgName")) return 1;
    page.onEvent(enter);
    if (!has("Stop")) return 2;
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!page.tick()) {
        if (std::chrono::steady_clock::now() > deadline) return 3;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (!has("Quick Sort")) return 4;
    page.onEvent(enter);
    if (!has("Start") || !has("Quick Sort")) return 5;
    arrow(Event::Arrow::Down);
    arrow(Event::Arrow::Right);
    page.onEvent(enter);
    if (!has("Time(ms)v")) return 6;
    arrow(Event::Arrow::Up);
    page.onEvent(enter);
    if (has("Quick Sort")) return 7;
    const auto completionDeadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (has("Stop")) {
        page.tick();
        if (std::chrono::steady_clock::now() > completionDeadline) return 8;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    for (const char* name : {"Quick Sort", "Merge Sort", "Insertion Sort",
                             "Selection Sort", "Bubble Sort", "Shell Sort",
                             "Heap Sort", "Radix Sort", "Natural Merge Sort",
                             "Three-Way Quick Sort", "Intro Sort", "Adaptive Sort"}) {
        if (!has(name)) return 9;
    }
    page.stop();
}
