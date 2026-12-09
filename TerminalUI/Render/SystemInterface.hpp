#pragma once
#include <chrono>
#include <optional>

#include "Types.hpp"

namespace TerminalUI {

// timeout 为空表示无限等待；超时未读到按键时返回 std::nullopt。
std::optional<Event> waitKey(
    std::optional<std::chrono::milliseconds> timeout = std::nullopt);
void flushTerminalBuffer();
Size getTerminalSize();

}  // namespace TerminalUI
