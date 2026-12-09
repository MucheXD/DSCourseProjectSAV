#include "SystemInterface.hpp"

#include <cerrno>
#include <chrono>
#include <optional>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#endif

namespace TerminalUI {

namespace {

// Control 事件的 data 是逻辑键的 ASCII 值：0x01-0x1F 映射到 '@'-'_'。
// 因此 Esc 与 Ctrl+[ 同为 0x5B，二者在终端字节层面本来就不可区分。
char controlData(int ch) {
    if (ch == 127) return '?';
    return static_cast<char>(ch + '@');
}

}  // namespace

// 解析复合按键
std::optional<Event> waitKey(std::optional<std::chrono::milliseconds> timeout) {
#ifdef _WIN32
    if (timeout && timeout->count() < 0)
        throw std::invalid_argument("waitKey: negative timeout");
    DWORD waitTime = INFINITE;
    if (timeout) {
        const long long ms = timeout->count();
        if (ms < static_cast<long long>(INFINITE)) {
            waitTime = static_cast<DWORD>(ms);
        }
    }
    HANDLE inputHandle = GetStdHandle(STD_INPUT_HANDLE);
    if (inputHandle == INVALID_HANDLE_VALUE) {
        throw std::system_error(static_cast<int>(GetLastError()),
                                std::system_category(), "GetStdHandle");
    }
    switch (WaitForSingleObject(inputHandle, waitTime)) {
        case WAIT_OBJECT_0:
            break;
        case WAIT_TIMEOUT:
            return std::nullopt;
        default:
            throw std::system_error(static_cast<int>(GetLastError()),
                                    std::system_category(),
                                    "WaitForSingleObject");
    }
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        ch = _getch();
        Event::Arrow arrow{};
        switch (ch) {
            case 72:
                arrow = Event::Arrow::Up;
                break;
            case 80:
                arrow = Event::Arrow::Down;
                break;
            case 75:
                arrow = Event::Arrow::Left;
                break;
            case 77:
                arrow = Event::Arrow::Right;
                break;
            default:
                return {Event::Type::Raw, {}, static_cast<char>(ch)};
        }
        return {Event::Type::Arrow, arrow, static_cast<char>(arrow)};
    }
#else
    static int pending = -1;
    termios original{};
    if (tcgetattr(STDIN_FILENO, &original) == -1)
        throw std::system_error(errno, std::generic_category(), "tcgetattr");
    termios input = original;
    input.c_lflag &= ~(ICANON | ECHO);
    input.c_cc[VMIN] = 1;
    input.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &input) == -1)
        throw std::system_error(errno, std::generic_category(), "tcsetattr");

    auto readByte = []() -> int {
        unsigned char byte;
        ssize_t count;
        do {
            count = read(STDIN_FILENO, &byte, 1);
        } while (count == -1 && errno == EINTR);
        if (count == -1)
            throw std::system_error(errno, std::generic_category(), "read");
        if (count == 0) throw std::runtime_error("terminal input closed");
        return byte;
    };
    auto available = []() -> bool {
        int count = 0;
        if (ioctl(STDIN_FILENO, FIONREAD, &count) == -1)
            throw std::system_error(errno, std::generic_category(),
                                    "ioctl FIONREAD");
        return count > 0;
    };

    // 等待输入可读；timeout 为空时无限等待，超时返回 false
    auto waitReadable = [&]() -> bool {
        if (pending >= 0) return true;
        std::optional<std::chrono::steady_clock::time_point> deadline;
        if (timeout)
            deadline = std::chrono::steady_clock::now() + *timeout;
        for (;;) {
            int waitMs = -1;
            if (deadline) {
                const auto remaining =
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        *deadline - std::chrono::steady_clock::now());
                if (remaining.count() <= 0) return false;
                waitMs = static_cast<int>(remaining.count());
            }
            pollfd pfd{STDIN_FILENO, POLLIN, 0};
            const int result = poll(&pfd, 1, waitMs);
            if (result == -1) {
                if (errno == EINTR) continue;
                throw std::system_error(errno, std::generic_category(),
                                        "poll");
            }
            return result > 0;
        }
    };

    auto readEvent = [&]() -> std::optional<Event> {
        if (!waitReadable()) return std::nullopt;
        int ch;
        Event event{};
        if (pending >= 0) {
            ch = pending;
            pending = -1;
        } else {
            ch = readByte();
        }
        if (ch == 27 && available()) {
            int second = readByte();
            if ((second == '[' || second == 'O') && available()) {
                int third = readByte();
                Event::Arrow arrow{};
                bool isArrow = true;
                switch (third) {
                    case 'A':
                        arrow = Event::Arrow::Up;
                        break;
                    case 'B':
                        arrow = Event::Arrow::Down;
                        break;
                    case 'C':
                        arrow = Event::Arrow::Right;
                        break;
                    case 'D':
                        arrow = Event::Arrow::Left;
                        break;
                    default:
                        pending = third;
                        isArrow = false;
                        break;
                }
                if (isArrow)
                    event = {Event::Type::Arrow, static_cast<char>(arrow)};
                else
                    event = {Event::Type::Alt, static_cast<char>(second)};
            } else {
                event = {Event::Type::Alt, static_cast<char>(second)};
            }
        } else if (ch < 32 || ch == 127) {
            event = {Event::Type::Control, controlData(ch)};
        } else {
            event = {Event::Type::Raw, static_cast<char>(ch)};
        }
        return event;
    };

    try {
        const std::optional<Event> result = readEvent();
        if (tcsetattr(STDIN_FILENO, TCSANOW, &original) == -1)
            throw std::system_error(errno, std::generic_category(),
                                    "restore termios");
        return result;
    } catch (...) {
        tcsetattr(STDIN_FILENO, TCSANOW, &original);
        throw;
    }
#endif
#ifdef _WIN32
    if (ch < 32 || ch == 127)
        return {Event::Type::Control, {}, controlData(ch)};
    return {Event::Type::Raw, {}, static_cast<char>(ch)};
#endif
}

// 缓冲区清理
void flushTerminalBuffer() {
#ifdef _WIN32
    while (_kbhit()) _getch();
#else
    tcflush(STDIN_FILENO, TCIFLUSH);
#endif
}

Size getTerminalSize() {
#if defined(_WIN32)
    // 尝试直接打开控制台输出设备 "CONOUT$"
    // 这样即使 stdout 被重定向也能获取到控制台大小
    HANDLE hConsole = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                  OPEN_EXISTING, 0, NULL);
    if (hConsole == INVALID_HANDLE_VALUE) {
        // 如果打开 CONOUT$ 失败，降级尝试获取标准输出句柄
        hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    if (hConsole != INVALID_HANDLE_VALUE) {
        CONSOLE_SCREEN_BUFFER_INFO csbi;
        if (GetConsoleScreenBufferInfo(hConsole, &csbi)) {
            // 如果是通过 CreateFile 打开的句柄，记得关闭
            // 注意：不要关闭从 GetStdHandle 获取的全局句柄
            if (hConsole != GetStdHandle(STD_OUTPUT_HANDLE)) {
                CloseHandle(hConsole);
            }
            return {csbi.srWindow.Right - csbi.srWindow.Left + 1,
                    csbi.srWindow.Bottom - csbi.srWindow.Top + 1};
        }
        if (hConsole != GetStdHandle(STD_OUTPUT_HANDLE)) {
            CloseHandle(hConsole);
        }
    }
    return {80, 24};  // 彻底失败时的默认值
#else
    // Linux / macOS 保持原样
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
        return {w.ws_col, w.ws_row};
    }
    // 如果标准输出被重定向，尝试从控制台设备直接读取
    int fd = open("/dev/tty", O_RDONLY);
    if (fd >= 0) {
        if (ioctl(fd, TIOCGWINSZ, &w) == 0) {
            close(fd);
            return {w.ws_col, w.ws_row};
        }
        close(fd);
    }
    return {80, 24};
#endif
}

}  // namespace TerminalUI