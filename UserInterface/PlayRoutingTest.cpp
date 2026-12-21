#include <chrono>
#include <fstream>
#include <iostream>
#include <regex>
#include <thread>

#include "PlayRouting.hpp"

namespace {
struct SampleFixture {
    std::filesystem::path original = std::filesystem::current_path();
    std::filesystem::path directory =
        std::filesystem::temp_directory_path() /
        ("dscpsav-routing-" +
         std::to_string(
             std::chrono::steady_clock::now().time_since_epoch().count()));

    SampleFixture() {
        std::filesystem::create_directories(directory / "data");
        std::ofstream(directory / "data/ascending.txt")
            << "1 2 3 4 5 6 7 8 9 10\n";
        std::filesystem::current_path(directory);
    }
    ~SampleFixture() {
        std::filesystem::current_path(original);
        std::filesystem::remove(directory / "data/ascending.txt");
        std::filesystem::remove(directory / "data");
        std::filesystem::remove(directory);
    }
};
}  // namespace

int main() {
    SampleFixture fixture;
    SortAlgorithm::SortRouter router;
    router.setData({3, 1, 2});
    if (!router.analyze() || static_cast<int>(router.getData()[0]) != 3 ||
        static_cast<int>(router.getData()[1]) != 1 ||
        static_cast<int>(router.getData()[2]) != 2 ||
        router.getFeatures().n != 3 ||
        router.getDecision() == SortAlgorithm::SortRouter::Route::Pending)
        return 7;
    PlayRouting page;
    const std::regex selectedRule{"\033\\[0;32;49m +Already monotonic"};
    auto render = [&] { return page.Render({160, 24}, true).Render(); };
    auto screen = render();
    if (screen.find("ascending.txt") == std::string::npos ||
        screen.find("Load") == std::string::npos ||
        screen.find("Adaptive Sort") == std::string::npos ||
        screen.find("Merge Sort") == std::string::npos ||
        screen.find("Intro Sort", screen.find("Intro Sort") + 1) ==
            std::string::npos ||
        screen.find("Already monotonic") == std::string::npos ||
        screen.find("Otherwise") == std::string::npos ||
        screen.find("Scan(ms)") == std::string::npos) {
        std::cerr << "Initial layout mismatch\n" << screen;
        return 1;
    }
    const TerminalUI::Event enter{TerminalUI::Event::Type::Control, 'J'};
    const TerminalUI::Event right{
        TerminalUI::Event::Type::Arrow,
        static_cast<char>(TerminalUI::Event::Arrow::Right)};
    page.onEvent(right);
    if (!page.onEvent(enter)) return 2;
    screen = render();
    if (screen.find("n=10") == std::string::npos ||
        screen.find("repetitions=500000 ") == std::string::npos ||
        screen.find("n/log2 n") == std::string::npos ||
        screen.find("Almost monotonic") >= screen.find("Few distinct values") ||
        screen.find("Ready-run Special Sort") == std::string::npos ||
        screen.find("Start") == std::string::npos) {
        std::cerr << "Loaded controls mismatch\n" << screen;
        return 3;
    }
    if (!page.onEvent(enter)) {
        std::cerr << "Start event failed\n" << render();
        return 4;
    }
    const auto deadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(10);
    bool routeShown = false;
    while (std::chrono::steady_clock::now() < deadline) {
        if (page.tick()) {
            screen = render();
            if (std::regex_search(screen, selectedRule)) {
                routeShown = screen.find("Stop") != std::string::npos &&
                             screen.find("Start") == std::string::npos;
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (!routeShown) {
        std::cerr << "Route publication failed\n" << render();
        return 5;
    }
    bool finished = false;
    const auto completionDeadline =
        std::chrono::steady_clock::now() + std::chrono::seconds(60);
    while (std::chrono::steady_clock::now() < completionDeadline) {
        if (page.tick()) {
            screen = render();
            if (screen.find("Load") != std::string::npos) {
                finished = true;
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (!finished) {
        std::cerr << "Completion failed\n" << render();
        return 6;
    }
    screen = render();
    if (screen.find("Load") == std::string::npos ||
        screen.find("Adaptive Sort") == std::string::npos)
        return 6;
    if (!page.onEvent(right) || !page.onEvent(enter)) return 8;
    screen = render();
    if (screen.find("Start") == std::string::npos ||
        std::regex_search(screen, selectedRule))
        return 9;
    return 0;
}
