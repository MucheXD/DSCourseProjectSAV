#include "RankMode.hpp"

using namespace TerminalUI;

int main() {
    RankMode page;
    const Event enter{Event::Type::Control, 'J'};
    auto arrow = [&](Event::Arrow key) {
        return page.onEvent({Event::Type::Arrow, static_cast<char>(key)});
    };
    auto screen = [&] { return page.Render({140, 12}, true).Render(); };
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
    page.stop();
}
